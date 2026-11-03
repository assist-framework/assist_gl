#pragma once

// Optional compatibility-profile OpenGL shadow mapper for the ImGui viewer.
// One reusable depth map is rendered per light face; one color ping-pong pair
// combines shadows without ever sampling the currently bound render target.
// This leaves the normal SOFA rendering/picking pass untouched when disabled.

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/gl/GLContext.h>
#include <assist/gl/visual/VisualFlags.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace assist::gl {

class GLShadowRenderer {
public:
    GLShadowRenderer() = default;
    GLShadowRenderer(const GLShadowRenderer&) = delete;
    GLShadowRenderer& operator=(const GLShadowRenderer&) = delete;

    ~GLShadowRenderer() { release(); }

    const std::string& error() const { return m_error; }

    bool render(VisualFlags* flags, GLuint sceneFbo, GLuint sceneColor,
                GLuint sceneDepth, int width, int height,
                const GLdouble* sceneModelView, const GLdouble* sceneProjection,
                const BoundingBox& bbox)
    {
        if (!flags || !flags->get<LightFlags>()->d_shadows_enabled.getValue())
            return false;
        const auto* lighting = flags->get<LightFlags>();
        const auto lights = lighting->activeShadowLights();
        if (lights.empty() || width <= 0 || height <= 0 ||
            !GLContext::hasFiniteBounds(bbox) || bbox.norm() < 1.0e-9)
            return false;

        // Preserve the shader/FBO/VAO state as well as the compatibility
        // matrices. glPushAttrib alone does not preserve programmable state.
        GLint oldProgram = 0, oldDrawFbo = 0, oldReadFbo = 0;
        GLint oldMatrixMode = GL_MODELVIEW, oldActiveTexture = GL_TEXTURE0;
        GLint oldVao = 0, oldArrayBuffer = 0, oldElementBuffer = 0;
        std::array<GLint, 3> oldTextures{};
        glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &oldDrawFbo);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &oldReadFbo);
        glGetIntegerv(GL_MATRIX_MODE, &oldMatrixMode);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &oldArrayBuffer);
        glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &oldElementBuffer);
        for (int i = 0; i < 3; ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTextures[i]);
        }
        glActiveTexture(static_cast<GLenum>(oldActiveTexture));
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();

        bool success = ensurePrograms();
        const int resolution = std::clamp(lighting->d_shadow_resolution.getValue(), 512, 4096);
        if (success) success = ensureBuffers(resolution, width, height);

        GLdouble projectionView[16] = {};
        GLdouble inverseProjectionView[16] = {};
        multiply(sceneProjection, sceneModelView, projectionView);
        if (success) success = inverse(projectionView, inverseProjectionView);

        int passes = 0;
        GLuint sourceColor = sceneColor;
        for (unsigned lightIndex : lights) {
            if (!success) break;
            const auto& light = lighting->d_scene_lights.getValue().getLights(lightIndex);
            const bool directional = std::abs(light.lightPosition[3]) < 0.5f;
            const int faces = directional ? 1 : 6;
            for (int face = 0; face < faces; ++face) {
                GLdouble lightProjectionView[16] = {};
                if (!makeLightMatrices(light, bbox, directional ? -1 : face,
                                       lightProjectionView))
                    continue;
                if (!drawDepth(flags, resolution)) {
                    success = false;
                    break;
                }

                const int target = passes % 2;
                if (!composite(sourceColor, sceneDepth, m_pingTextures[target],
                               width, height, inverseProjectionView,
                               lightProjectionView, light, directional ? -1 : face,
                               static_cast<float>(lighting->d_shadow_strength.getValue()) /
                                   static_cast<float>(lights.size()),
                               lighting->d_shadow_bias.getValue(),
                               lighting->d_shadow_filter_radius.getValue(),
                               resolution)) {
                    success = false;
                    break;
                }
                sourceColor = m_pingTextures[target];
                ++passes;
            }
        }

        // Never partially replace the main image if a light pass failed.
        if (success && passes > 0)
            success = copyColor(sourceColor, sceneFbo, width, height);

        // The saved picking stencil remains in sceneFbo. No depth/stencil
        // write is performed during final color composition.
        flags->shadowPass = false;
        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(static_cast<GLenum>(oldMatrixMode));
        glUseProgram(static_cast<GLuint>(oldProgram));
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(oldDrawFbo));
        glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(oldReadFbo));
        glBindVertexArray(static_cast<GLuint>(oldVao));
        glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(oldArrayBuffer));
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLuint>(oldElementBuffer));
        for (int i = 0; i < 3; ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTextures[i]));
        }
        glActiveTexture(static_cast<GLenum>(oldActiveTexture));
        glPopClientAttrib();
        glPopAttrib();

        if (success && passes > 0)
            m_error.clear();
        else if (!success && m_error.empty())
            m_error = "OpenGL shadow rendering failed; scene rendering was left unchanged";
        return success && passes > 0;
    }

private:
    static void multiply(const GLdouble* a, const GLdouble* b, GLdouble* out) {
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r) {
                GLdouble v = 0;
                for (int k = 0; k < 4; ++k)
                    v += a[k * 4 + r] * b[c * 4 + k];
                out[c * 4 + r] = v;
            }
    }

    static bool inverse(const GLdouble* in, GLdouble* out) {
        GLdouble a[4][8] = {};
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) a[r][c] = in[c * 4 + r];
            a[r][4 + r] = 1.0;
        }
        for (int c = 0; c < 4; ++c) {
            int pivot = c;
            for (int r = c + 1; r < 4; ++r)
                if (std::abs(a[r][c]) > std::abs(a[pivot][c])) pivot = r;
            if (!std::isfinite(a[pivot][c]) || std::abs(a[pivot][c]) < 1.0e-14)
                return false;
            for (int j = 0; j < 8; ++j)
                std::swap(a[c][j], a[pivot][j]);
            const GLdouble scale = a[c][c];
            for (int j = 0; j < 8; ++j) a[c][j] /= scale;
            for (int r = 0; r < 4; ++r) {
                if (r == c) continue;
                const GLdouble factor = a[r][c];
                for (int j = 0; j < 8; ++j) a[r][j] -= factor * a[c][j];
            }
        }
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                out[c * 4 + r] = a[r][c + 4];
        return true;
    }

    template<class Light>
    static bool makeLightMatrices(const Light& light, const BoundingBox& bbox,
                                  int face, GLdouble* output)
    {
        const double radius = std::max(bbox.norm(), 0.1);
        const Vec3d center = bbox.center();
        const auto& p = light.lightPosition;

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        if (face < 0) {
            const double norm = std::sqrt(double(p[0]) * p[0] +
                                          double(p[1]) * p[1] +
                                          double(p[2]) * p[2]);
            if (!std::isfinite(norm) || norm <= 1.0e-8) return false;
            const double x = p[0] / norm, y = p[1] / norm, z = p[2] / norm;
            const double span = radius * 1.15;
            glMatrixMode(GL_PROJECTION);
            glOrtho(-span, span, -span, span, radius * 0.05, radius * 6.0);
            glMatrixMode(GL_MODELVIEW);
            const double upX = 0.0;
            const double upY = std::abs(y) > 0.95 ? 0.0 : 1.0;
            const double upZ = std::abs(y) > 0.95 ? 1.0 : 0.0;
            gluLookAt(center[0] + 2.5 * radius * x,
                      center[1] + 2.5 * radius * y,
                      center[2] + 2.5 * radius * z,
                      center[0], center[1], center[2], upX, upY, upZ);
        } else {
            constexpr double directions[6][3] = {
                { 1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
            };
            constexpr double ups[6][3] = {
                {0, -1, 0}, {0, -1, 0}, {0, 0, 1},
                {0, 0, -1}, {0, -1, 0}, {0, -1, 0}
            };
            if (face >= 6) return false;
            const double dx = p[0] - center[0];
            const double dy = p[1] - center[1];
            const double dz = p[2] - center[2];
            const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (!std::isfinite(distance)) return false;
            const double farPlane = std::max(radius * 2.0, distance + radius * 2.0);
            const double nearPlane = std::min(farPlane * 0.01, radius * 0.015);
            glMatrixMode(GL_PROJECTION);
            gluPerspective(90.0, 1.0, std::max(0.0001, nearPlane), farPlane);
            glMatrixMode(GL_MODELVIEW);
            gluLookAt(p[0], p[1], p[2],
                      p[0] + directions[face][0],
                      p[1] + directions[face][1],
                      p[2] + directions[face][2],
                      ups[face][0], ups[face][1], ups[face][2]);
        }

        GLdouble projection[16], modelview[16];
        glGetDoublev(GL_PROJECTION_MATRIX, projection);
        glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
        multiply(projection, modelview, output);
        return true;
    }

    static GLuint compile(GLenum stage, const char* source) {
        const GLuint shader = glCreateShader(stage);
        if (!shader) return 0;
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint status = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
        if (status != GL_TRUE) {
            GLint size = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &size);
            std::string log(static_cast<size_t>(std::max(size, 1)), '\0');
            glGetShaderInfoLog(shader, size, nullptr, &log[0]);
            std::cerr << "[GLShadowRenderer] Shader compile failed: " << log << '\n';
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    }

    static GLuint link(GLuint vertex, GLuint fragment) {
        const GLuint program = glCreateProgram();
        if (!program) return 0;
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);
        GLint ok = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (ok != GL_TRUE) {
            GLint size = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &size);
            std::string log(static_cast<size_t>(std::max(size, 1)), '\0');
            glGetProgramInfoLog(program, size, nullptr, &log[0]);
            std::cerr << "[GLShadowRenderer] Program link failed: " << log << '\n';
            glDeleteProgram(program);
            return 0;
        }
        return program;
    }

    bool ensurePrograms() {
        if (m_compositeProgram && m_copyProgram) return true;
        if (m_programFailure) return false;

        static const char* vertex = R"glsl(
#version 120
void main() {
    gl_Position = gl_Vertex;
    gl_TexCoord[0] = gl_MultiTexCoord0;
}
)glsl";
        static const char* shadow = R"glsl(
#version 120
uniform sampler2D uColor;
uniform sampler2D uDepth;
uniform sampler2D uShadow;
uniform mat4 uInverseScenePV;
uniform mat4 uLightPV;
uniform vec3 uLightPosition;
uniform int uFace;
uniform float uStrength;
uniform float uBias;
uniform float uRadius;
uniform float uMapSize;

int dominantFace(vec3 d) {
    vec3 a = abs(d);
    if (a.x >= a.y && a.x >= a.z) return d.x >= 0.0 ? 0 : 1;
    if (a.y >= a.z) return d.y >= 0.0 ? 2 : 3;
    return d.z >= 0.0 ? 4 : 5;
}
void main() {
    vec2 uv = gl_TexCoord[0].xy;
    vec4 color = texture2D(uColor, uv);
    float depth = texture2D(uDepth, uv).r;
    if (depth >= 0.9999999) {
        gl_FragColor = color;
        return;
    }
    vec4 world = uInverseScenePV * vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    if (abs(world.w) < 1.0e-8) {
        gl_FragColor = color;
        return;
    }
    world /= world.w;
    if (uFace >= 0 && dominantFace(world.xyz - uLightPosition) != uFace) {
        gl_FragColor = color;
        return;
    }
    vec4 clip = uLightPV * world;
    if (clip.w <= 0.0) {
        gl_FragColor = color;
        return;
    }
    vec3 projected = clip.xyz / clip.w * 0.5 + 0.5;
    if (projected.x < 0.0 || projected.x > 1.0 ||
        projected.y < 0.0 || projected.y > 1.0 ||
        projected.z <= 0.0 || projected.z >= 1.0) {
        gl_FragColor = color;
        return;
    }
    float blocked = 0.0;
    vec2 texel = vec2(uRadius / uMapSize);
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float occluder = texture2D(uShadow,
                clamp(projected.xy + vec2(float(x), float(y)) * texel,
                      vec2(0.0), vec2(1.0))).r;
            blocked += projected.z - uBias > occluder ? 1.0 : 0.0;
        }
    }
    float attenuation = clamp(1.0 - uStrength * blocked / 9.0, 0.0, 1.0);
    gl_FragColor = vec4(color.rgb * attenuation, color.a);
}
)glsl";
        static const char* copy = R"glsl(
#version 120
uniform sampler2D uColor;
void main() {
    gl_FragColor = texture2D(uColor, gl_TexCoord[0].xy);
}
)glsl";
        const GLuint vs = compile(GL_VERTEX_SHADER, vertex);
        const GLuint fs = compile(GL_FRAGMENT_SHADER, shadow);
        const GLuint cs = compile(GL_FRAGMENT_SHADER, copy);
        if (vs && fs && cs) {
            m_compositeProgram = link(vs, fs);
            m_copyProgram = link(vs, cs);
        }
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        if (cs) glDeleteShader(cs);
        if (!m_compositeProgram || !m_copyProgram) {
            m_programFailure = true;
            m_error = "Could not compile shadow-compositing shaders";
            return false;
        }
        return true;
    }

    bool ensureBuffers(int resolution, int width, int height) {
        if (m_shadowFbo && m_resolution == resolution &&
            m_width == width && m_height == height)
            return true;
        releaseTextures();
        m_resolution = resolution;
        m_width = width;
        m_height = height;

        glGenFramebuffers(1, &m_shadowFbo);
        glGenTextures(1, &m_shadowTexture);
        glBindTexture(GL_TEXTURE_2D, m_shadowTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, resolution, resolution,
                     0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, m_shadowFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                               GL_TEXTURE_2D, m_shadowTexture, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            m_error = "Shadow depth framebuffer is incomplete";
            releaseTextures();
            return false;
        }

        glGenFramebuffers(1, &m_composeFbo);
        glGenTextures(2, m_pingTextures);
        for (GLuint& texture : m_pingTextures) {
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, m_composeFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, m_pingTextures[0], 0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            m_error = "Shadow color framebuffer is incomplete";
            releaseTextures();
            return false;
        }
        return true;
    }

    bool drawDepth(VisualFlags* flags, int resolution) {
        // The previous compositing pass sampled m_shadowTexture on unit 2.
        // Never leave the depth attachment bound for sampling while writing
        // it again: that is an undefined framebuffer-texture feedback loop.
        for (int unit = 0; unit < 3; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        }
        glActiveTexture(GL_TEXTURE0);

        glBindFramebuffer(GL_FRAMEBUFFER, m_shadowFbo);
        glViewport(0, 0, resolution, resolution);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glUseProgram(0);
        glDisable(GL_BLEND);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_ALPHA_TEST);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glClearDepth(1.0);
        glClear(GL_DEPTH_BUFFER_BIT);

        flags->shadowPass = true;
        GLContext::getGlContext()->draw(flags, true);
        flags->shadowPass = false;
        const GLenum error = glGetError();
        if (error != GL_NO_ERROR) {
            m_error = "OpenGL light depth pass failed (GL error " +
                      std::to_string(static_cast<unsigned>(error)) + ")";
            return false;
        }
        return true;
    }

    static void fullscreenQuad() {
        glBegin(GL_QUADS);
        glTexCoord2f(0.f, 0.f); glVertex2f(-1.f, -1.f);
        glTexCoord2f(1.f, 0.f); glVertex2f( 1.f, -1.f);
        glTexCoord2f(1.f, 1.f); glVertex2f( 1.f,  1.f);
        glTexCoord2f(0.f, 1.f); glVertex2f(-1.f,  1.f);
        glEnd();
    }

    void setupFullscreen(int width, int height) {
        glViewport(0, 0, width, height);
        glDisable(GL_LIGHTING);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_FOG);
        glDisable(GL_COLOR_LOGIC_OP);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_FALSE);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }

    bool composite(GLuint sourceColor, GLuint sceneDepth, GLuint targetColor,
                   int width, int height, const GLdouble* inverseScenePV,
                   const GLdouble* lightPV,
                   const LightFlags::SceneLights::LighParams& light,
                   int face, float strength, float bias, float softness,
                   int resolution)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_composeFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, targetColor, 0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            m_error = "Shadow compositing framebuffer incomplete";
            return false;
        }
        setupFullscreen(width, height);
        glUseProgram(m_compositeProgram);

        const auto uni = [this](const char* name) {
            return glGetUniformLocation(m_compositeProgram, name);
        };
        glUniform1i(uni("uColor"), 0);
        glUniform1i(uni("uDepth"), 1);
        glUniform1i(uni("uShadow"), 2);
        GLfloat im[16], lm[16];
        for (int i = 0; i < 16; ++i) {
            im[i] = static_cast<GLfloat>(inverseScenePV[i]);
            lm[i] = static_cast<GLfloat>(lightPV[i]);
        }
        glUniformMatrix4fv(uni("uInverseScenePV"), 1, GL_FALSE, im);
        glUniformMatrix4fv(uni("uLightPV"), 1, GL_FALSE, lm);
        glUniform3f(uni("uLightPosition"), light.lightPosition[0],
                    light.lightPosition[1], light.lightPosition[2]);
        glUniform1i(uni("uFace"), face);
        glUniform1f(uni("uStrength"), std::clamp(strength, 0.f, 1.f));
        glUniform1f(uni("uBias"), std::max(0.f, bias));
        glUniform1f(uni("uRadius"), std::max(0.f, softness));
        glUniform1f(uni("uMapSize"), static_cast<float>(resolution));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sourceColor);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, sceneDepth);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, m_shadowTexture);
        glActiveTexture(GL_TEXTURE0);
        fullscreenQuad();
        return glGetError() == GL_NO_ERROR;
    }

    bool copyColor(GLuint sourceColor, GLuint sceneFbo, int width, int height) {
        glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        setupFullscreen(width, height);
        glUseProgram(m_copyProgram);
        glUniform1i(glGetUniformLocation(m_copyProgram, "uColor"), 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sourceColor);
        fullscreenQuad();
        return glGetError() == GL_NO_ERROR;
    }

    void releaseTextures() {
        if (m_shadowTexture) glDeleteTextures(1, &m_shadowTexture);
        if (m_pingTextures[0] || m_pingTextures[1])
            glDeleteTextures(2, m_pingTextures);
        if (m_shadowFbo) glDeleteFramebuffers(1, &m_shadowFbo);
        if (m_composeFbo) glDeleteFramebuffers(1, &m_composeFbo);
        m_shadowTexture = m_shadowFbo = m_composeFbo = 0;
        m_pingTextures[0] = m_pingTextures[1] = 0;
        m_width = m_height = m_resolution = 0;
    }

    void release() {
        releaseTextures();
        if (m_compositeProgram) glDeleteProgram(m_compositeProgram);
        if (m_copyProgram) glDeleteProgram(m_copyProgram);
        m_compositeProgram = m_copyProgram = 0;
    }

    GLuint m_shadowFbo = 0;
    GLuint m_shadowTexture = 0;
    GLuint m_composeFbo = 0;
    GLuint m_pingTextures[2] = {0, 0};
    GLuint m_compositeProgram = 0;
    GLuint m_copyProgram = 0;
    int m_resolution = 0;
    int m_width = 0;
    int m_height = 0;
    bool m_programFailure = false;
    std::string m_error;
};

} // namespace assist::gl
