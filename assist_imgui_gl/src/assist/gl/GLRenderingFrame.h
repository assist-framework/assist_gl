#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/visual/imgui.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/visual/SelectionOutline.h>

#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

//#define RENDER_BUFFER

namespace assist::gl {

class GLRenderingFrame : public core::ParamsContainer {
public:

    Params<Vec3f> d_backgroundColor;
    Params<std::string> d_resolution;

    GLRenderingFrame()
    : d_backgroundColor(_init(Vec3f(0.2f, 0.2f, 0.2f),"backgroundColor","Background color of the scene"))
    , d_resolution(_init("resolution","Rendering resolution (e.g. 1920x1080)"))
    {
        m_imageTexture = 0;
        m_frameBuff = 0;
        m_depthBuff = 0;

        m_rendering_factor = 1.0;

        m_interaction = NULL;
        m_camera = NULL;

        m_hovered = false;

        d_resolution.add_callback([this]() {
            if (d_resolution.getValue() == std::string("Full-size"))
                set_rendering_factor(1.0);
            else if (d_resolution.getValue() == std::string("Half-size"))
                set_rendering_factor(0.5);
            else
                set_rendering_factor(0.25);
        });

        m_visual_flags.get<GeneralFlags>();
        m_visual_flags.get<ModelDisplayFlags>();
    }

    double get_rendering_factor() { return m_rendering_factor; }


    ~GLRenderingFrame() override
    {
        deleteBuffers();
    }

    void deleteBuffers()
    {
        if (m_imageTexture) glDeleteTextures(1, &m_imageTexture);
        if (m_frameBuff) glDeleteFramebuffers(1, &m_frameBuff);

#ifdef RENDER_BUFFER
        if (m_depthBuff) glDeleteRenderbuffers(1, &m_depthBuff);
#else
        if (m_depthBuff) glDeleteTextures(1, &m_depthBuff);
#endif

        m_imageTexture = 0;
        m_depthBuff = 0;
        m_frameBuff = 0;
    }

    void initVisual(double sz_x, double sz_y)
    {
        deleteBuffers();

        glGenFramebuffers(1, &m_frameBuff);
        glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);

        glGenTextures(1, &m_imageTexture);
        glBindTexture(GL_TEXTURE_2D, m_imageTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     sz_x, sz_y, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER,
                               GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D,
                               m_imageTexture,
                               0);

        GLenum drawBuffers[1] = {GL_COLOR_ATTACHMENT0};
        glDrawBuffers(1, drawBuffers);

#ifdef RENDER_BUFFER
        glGenRenderbuffers(1, &m_depthBuff);
        glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuff);
        glRenderbufferStorage(GL_RENDERBUFFER,
                              GL_DEPTH24_STENCIL8,
                              sz_x, sz_y);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);

        glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,
                                  GL_DEPTH_STENCIL_ATTACHMENT,
                                  GL_RENDERBUFFER,
                                  m_depthBuff);
#else
        glGenTextures(1, &m_depthBuff);
        glBindTexture(GL_TEXTURE_2D, m_depthBuff);
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER,
                        GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MAG_FILTER,
                        GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0,
                     GL_DEPTH24_STENCIL8,
                     sz_x, sz_y, 0,
                     GL_DEPTH_STENCIL,
                     GL_UNSIGNED_INT_24_8,
                     NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER,
                               GL_DEPTH_STENCIL_ATTACHMENT,
                               GL_TEXTURE_2D,
                               m_depthBuff,
                               0);
#endif

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        m_viewportSize = Vec2d(sz_x, sz_y);

        if (m_camera)
            m_camera->window_size_changed(sz_x, sz_y);
    }


    const char *GetGlExtensionsList()
    {
        return reinterpret_cast<const char *>(glGetString(GL_EXTENSIONS));
    }


    bool CanUseGlExtension(const std::string &ext)
    {
        const char *extensions = GetGlExtensionsList();

        if (extensions &&
            std::string(extensions).find(ext) != std::string::npos)
            return true;

        return false;
    }

    void preDraw(double sz_x, double sz_y)
    {
        if (m_viewportSize[0] != sz_x ||
            m_viewportSize[1] != sz_y) {
            initVisual(sz_x, sz_y);
        }

        glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);
        glBindTexture(GL_TEXTURE_2D, m_imageTexture);

        glViewport(0, 0,
                   static_cast<GLsizei>(m_viewportSize[0]),
                   static_cast<GLsizei>(m_viewportSize[1]));

        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MAG_FILTER,
                        GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER,
                        GL_NEAREST);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

        glClearColor(d_backgroundColor.getValue()[0],
                     d_backgroundColor.getValue()[1],
                     d_backgroundColor.getValue()[2],
                     1);

        glStencilMask(0xff);
        glClearStencil(0);

        glClear(GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT |
                GL_STENCIL_BUFFER_BIT);

        glClearDepth(1.0);

        const size_t count =
            size_t(int(m_viewportSize[0])) *
            size_t(int(m_viewportSize[1]));

        m_pickStencil.assign(count, 0);
        m_selectedMask.assign(count, 0);

        m_visual_flags.selectionMaskPass = false;
        m_visual_flags.get<GeneralFlags>()->activateGlOptions();
    }

    void doDraw()
    {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glEnable(GL_LIGHTING);

        m_visual_flags.get<GeneralFlags>()->preDraw();

        // Initialize bounds and any unset camera before renderCamera uses them.
        GLContext::getGlContext()->prepareFrame(&m_visual_flags);

        if (m_camera)
            m_camera->renderCamera(getViewPort()[0],
                                   getViewPort()[1]);

        // Fixed-function OpenGL transforms GL_POSITION immediately with the
        // current MODELVIEW. Submit scene lights after installing the camera,
        // so light positions/directions are expressed in world coordinates.
        glMatrixMode(GL_MODELVIEW);
        m_visual_flags.get<LightFlags>()->preDraw(GLContext::getGlContext()->getBBox());

        glGetDoublev(GL_PROJECTION_MATRIX, m_projection);
        glGetDoublev(GL_MODELVIEW_MATRIX, m_modelview);

        /*
         * PASS 1: normal rendering + picking.
         *
         * Picking uses GL_KEEP on depth failure, so the final stencil contains
         * the ID of the visible object at every pixel.
         */
        m_pickModels.clear();
        m_visual_flags.selectionMaskPass = false;
        m_visual_flags.pickModels = &m_pickModels;

        GLContext::getGlContext()->draw(&m_visual_flags, true);

        m_visual_flags.pickModels = nullptr;

        /*
         * Save the picking stencil NOW.
         *
         * The OpenGL stencil buffer will be reused later for the outline pass,
         * so pick() reads this CPU copy instead of glReadPixels().
         */
        readStencil(m_pickStencil);

        // No later rendering is allowed to alter picking information.
        glStencilMask(0x00);
        glDisable(GL_STENCIL_TEST);
    }

    void postDraw()
    {
        /*
         * Helpers/overlays belong to the normal image, but not to picking and
         * not to the selected-object silhouette.
         */
        glStencilMask(0x00);
        glDisable(GL_STENCIL_TEST);

        m_visual_flags.get<GeneralFlags>()->postDraw(
            GLContext::getGlContext()->getBBox());
        m_visual_flags.get<LightFlags>()->postDraw(GLContext::getGlContext()->getBBox());

        /*
         * PASS 2: selected-object silhouette only.
         *
         * The color image is protected. The depth buffer is ignored.
         * Every selected object writes stencil value 1.
         */
        renderSelectionMask();

        std::vector<OutlineRun> outline;

        const int w = int(m_viewportSize[0]);
        const int h = int(m_viewportSize[1]);

        if (w > 0 &&
            h > 0 &&
            m_selectedMask.size() == size_t(w) * size_t(h)) {
            outline = selectionOutline(
                m_selectedMask,
                w,
                h,
                std::max(1, int(2 * m_rendering_factor)));
        }

        glFlush();
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ImTextureID id =
            (ImTextureID)((long)m_imageTexture);

        ImGui::Image(id,
                     ImGui::GetWindowSize(),
                     ImVec2(0, 1),
                     ImVec2(1, 0));

        m_hovered = ImGui::IsItemHovered();

        const ImVec2 origin = ImGui::GetItemRectMin();
        const ImVec2 size = ImGui::GetItemRectSize();
        m_imageRectOrigin = origin;
        m_imageRectSize = size;

        if (m_viewportSize[0] > 0 &&
            m_viewportSize[1] > 0) {
            const float sx =
                size.x / m_viewportSize[0];
            const float sy =
                size.y / m_viewportSize[1];

            auto *dl = ImGui::GetWindowDrawList();

            for (const auto &run : outline) {
                ImVec2 a(
                    origin.x + run.x * sx,
                    origin.y +
                        (m_viewportSize[1] - run.y - 1) * sy);

                dl->AddRectFilled(
                    a,
                    ImVec2(a.x + run.width * sx,
                           a.y + sy),
                    IM_COL32(255, 220, 0, 255));
            }
        }

        if (m_hovered &&
            ImGui::GetIO().KeyAlt &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            const auto mouse = ImGui::GetMousePos();

            pick(
                (mouse.x - origin.x) *
                    m_viewportSize[0] / size.x,
                (size.y - (mouse.y - origin.y)) *
                    m_viewportSize[1] / size.y,
                ImGui::GetIO().KeyShift);
        }

        /*
         * C: fit/center the camera on the current selection.
         *
         * The shortcut is active while the rendering frame is hovered. This
         * avoids centering every GLRenderingFrame if several views are open.
         */
        if (m_hovered &&
            // ImGui::GetIO().KeyAlt &&
            ImGui::IsKeyPressed(ImGuiKey_C)) {
            centerOnSelection();
        }
    }

    void pick(double x, double y, bool toggle)
    {
        if (m_viewportSize[0] <= 0 ||
            m_viewportSize[1] <= 0)
            return;

        const int w = int(m_viewportSize[0]);
        const int h = int(m_viewportSize[1]);

        const GLint px =
            std::max(0, std::min(w - 1, int(x)));
        const GLint py =
            std::max(0, std::min(h - 1, int(y)));

        GLubyte modelId = 0;

        const size_t index =
            size_t(py) * size_t(w) + size_t(px);

        if (index < m_pickStencil.size())
            modelId = m_pickStencil[index];

        BaseVisualModel *picked = nullptr;

        if (modelId > 0 &&
            modelId <= m_pickModels.size()) {
            BaseVisualModel *candidate =
                m_pickModels[modelId - 1];

            if (candidate && !candidate->isEmpty())
                picked = candidate;
        }

        GLContext::getGlContext()->select(picked, toggle);
    }

    void draw(double sz_x, double sz_y)
    {
        if (!CanUseGlExtension(
                "GL_ARB_vertex_buffer_object"))
            return;

        glPushAttrib(GL_ALL_ATTRIB_BITS);

        preDraw(sz_x, sz_y);
        doDraw();
        postDraw();

        glPopAttrib();
    }

    void setCamera(BaseCamera *c)
    {
        m_camera = c;
    }

    void setInteraction(BaseInteraction *c)
    {
        m_interaction = c;
    }

    BaseCamera *getCamera()
    {
        return m_camera;
    }

    BaseInteraction *getInteraction()
    {
        return m_interaction;
    }

    inline void mouseLeftPressed(int x, int y)
    {
        if (!m_hovered)
            return;

        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->mouseLeftPressed(x, y);
        }
        else {
            if (m_camera)
                m_camera->mouseLeftPressed(x, y);
        }
    }

    void wheelEvent(double delta)
    {
        if (!m_hovered)
            return;

        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->wheelEvent(delta, true);
        }
        else {
            if (m_camera)
                m_camera->wheelEvent(delta, false);
        }
    }

    void mouseRightPressed(int x, int y)
    {
        if (!m_hovered)
            return;

        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->mouseRightPressed(x, y);
        }
        else {
            if (m_camera)
                m_camera->mouseRightPressed(x, y);
        }
    }

    void mouseMiddlePressed(int x, int y)
    {
        if (!m_hovered)
            return;

        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->mouseMiddlePressed(x, y);
        }
        else {
            if (m_camera)
                m_camera->mouseMiddlePressed(x, y);
        }
    }


    void mouseLeftReleased()
    {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->mouseLeftReleased();
        }
        else {
            if (m_camera)
                m_camera->mouseLeftReleased();
        }
    }

    void mouseRightReleased()
    {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->mouseRightReleased();
        }
        else {
            if (m_camera)
                m_camera->mouseRightReleased();
        }
    }

    void mouseMiddleReleased()
    {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->mouseMiddleReleased();
        }
        else {
            if (m_camera)
                m_camera->mouseMiddleReleased();
        }
    }


    void mouseMoveEvent(int x, int y)
    {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            if (m_interaction)
                m_interaction->mouseMoveEvent(x, y);
        }
        else {
            if (m_camera)
                m_camera->mouseMoveEvent(x, y);
        }
    }

    const ImVec2& imageRectOrigin() const { return m_imageRectOrigin; }
    const ImVec2& imageRectSize() const { return m_imageRectSize; }

    // Project through the SAME camera matrices as the rendered picking pass.
    // The output uses ImGui screen coordinates, not framebuffer coordinates.
    bool projectWorldPoint(const Vec3d& world, ImVec2& screen) const
    {
        if (m_viewportSize[0] <= 0 || m_viewportSize[1] <= 0 ||
            m_imageRectSize.x <= 0 || m_imageRectSize.y <= 0)
            return false;

        const GLint viewport[4] = {
            0, 0, int(m_viewportSize[0]), int(m_viewportSize[1])
        };
        GLdouble x = 0, y = 0, z = 0;
        if (gluProject(world[0], world[1], world[2], m_modelview,
                       m_projection, viewport, &x, &y, &z) != GL_TRUE ||
            !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
            z < 0.0 || z > 1.0)
            return false;

        screen.x = m_imageRectOrigin.x + float(x / m_viewportSize[0]) * m_imageRectSize.x;
        screen.y = m_imageRectOrigin.y +
                   float(1.0 - y / m_viewportSize[1]) * m_imageRectSize.y;
        return true;
    }

    // Screen-space arcball uses camera axes expressed in world coordinates.
    // Stored OpenGL modelview is column-major: the first and second rows are
    // camera right and camera up in world space.
    Vec3d cameraRightWorld() const {
        return Vec3d(m_modelview[0], m_modelview[4], m_modelview[8]);
    }
    Vec3d cameraUpWorld() const {
        return Vec3d(m_modelview[1], m_modelview[5], m_modelview[9]);
    }

    const Vec2d &getViewPort()
    {
        return m_viewportSize;
    }

    VisualFlags *getVisualFlags()
    {
        return &m_visual_flags;
    }

private:

    void readStencil(std::vector<unsigned char> &buffer)
    {
        const int w = int(m_viewportSize[0]);
        const int h = int(m_viewportSize[1]);

        if (w <= 0 || h <= 0) {
            buffer.clear();
            return;
        }

        const size_t count =
            size_t(w) * size_t(h);

        buffer.resize(count);

        glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);

        GLint oldPackBuffer = 0;
        glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,
                      &oldPackBuffer);

        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glPixelStorei(GL_PACK_ROW_LENGTH, 0);
        glPixelStorei(GL_PACK_SKIP_ROWS, 0);
        glPixelStorei(GL_PACK_SKIP_PIXELS, 0);

        glReadPixels(
            0, 0, w, h,
            GL_STENCIL_INDEX,
            GL_UNSIGNED_BYTE,
            buffer.data());

        glBindBuffer(GL_PIXEL_PACK_BUFFER,
                     oldPackBuffer);

        glPopClientAttrib();
    }


    bool hasSelectedModel() const
    {
        for (auto *model : m_pickModels) {
            if (model &&
                !model->isEmpty() &&
                model->d_show.getValue() &&
                model->isSelected())
                return true;
        }

        return false;
    }


    void renderSelectionMask()
    {
        const int w = int(m_viewportSize[0]);
        const int h = int(m_viewportSize[1]);

        if (w <= 0 || h <= 0) {
            m_selectedMask.clear();
            return;
        }

        const size_t count =
            size_t(w) * size_t(h);

        m_selectedMask.assign(count, 0);

        if (!hasSelectedModel())
            return;

        glPushAttrib(GL_ALL_ATTRIB_BITS);

        /*
         * Restore the exact camera matrices used by the normal pass.
         */
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadMatrixd(m_projection);

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadMatrixd(m_modelview);

        /*
         * Reuse only the stencil attachment.
         *
         * The normal picking stencil is already stored in m_pickStencil.
         */
        glStencilMask(0xff);
        glClearStencil(0);
        glClear(GL_STENCIL_BUFFER_BIT);

        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glColorMask(GL_FALSE,
                    GL_FALSE,
                    GL_FALSE,
                    GL_FALSE);

        /*
         * BaseVisualModel::do_draw()/do_drawTransparent() will only call draw
         * for selected models and will force stencil value 1.
         */
        m_visual_flags.selectionMaskPass = true;
        m_visual_flags.pickModels = nullptr;

        GLContext::getGlContext()->draw(&m_visual_flags, true);

        m_visual_flags.selectionMaskPass = false;

        readStencil(m_selectedMask);

        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();

        glMatrixMode(GL_PROJECTION);
        glPopMatrix();

        glMatrixMode(GL_MODELVIEW);

        glPopAttrib();
    }


    void centerOnSelection()
    {
        if (!m_camera)
            return;

        BoundingBox selectionBBox;
        bool found = false;

        for (auto *model : m_pickModels) {

            if (!model ||
                model->isEmpty() ||
                !model->d_show.getValue() ||
                !model->isSelected())
                continue;

            /*
             * Use the complete visual hierarchy of the selected model.
             * Calling computeBBox() directly would ignore visual children.
             */
            const BoundingBox objectBBox =
                model->getBoundingBox();

            selectionBBox.include(
                Vec3d(objectBBox.minBBoxPtr()));

            selectionBBox.include(
                Vec3d(objectBBox.maxBBoxPtr()));

            found = true;
        }

        if (!found)
            return;

        m_camera->fitBoundingBox(selectionBBox);
    }

private:
    GLdouble m_projection[16] = {};
    GLdouble m_modelview[16] = {};
    ImVec2 m_imageRectOrigin = ImVec2(0, 0);
    ImVec2 m_imageRectSize = ImVec2(0, 0);

    GLuint m_frameBuff;
    GLuint m_depthBuff;
    GLuint m_imageTexture;

    VisualFlags m_visual_flags;

    /*
     * Stable mapping between stencil IDs and models generated by PASS 1.
     */
    std::vector<BaseVisualModel *> m_pickModels;

    /*
     * CPU copy of PASS 1 stencil.
     * pick() reads this buffer after PASS 2 has reused the OpenGL stencil.
     */
    std::vector<unsigned char> m_pickStencil;

    /*
     * Binary mask generated by PASS 2:
     * 0 = background
     * 1 = selected-object projection
     */
    std::vector<unsigned char> m_selectedMask;

    BaseCamera *m_camera;
    BaseInteraction *m_interaction;

    Vec2d m_viewportSize;

    bool m_hovered;

    double m_rendering_factor;

    void set_rendering_factor(double d)
    {
        m_rendering_factor = d;
    }
};


}
