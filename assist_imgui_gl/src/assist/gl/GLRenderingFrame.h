#pragma once

#include <assist/gl/OpenGL.h>

#include <assist/visual/imgui.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/visual/SelectionOutline.h>
#include <assist/gl/GLShadowRenderer.h>
#include <assist/gl/camera/CameraHiddenCategories.h>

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
        // This depth/stencil texture has no mipmap chain. A mipmapped
        // minification filter would make it incomplete when sampled.
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MAG_FILTER, GL_NEAREST);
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

        // Black views can also be caused by an incomplete framebuffer.
        // Check only on creation/resize, not every rendered frame.
        const GLenum framebufferStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (framebufferStatus != GL_FRAMEBUFFER_COMPLETE)
            std::cerr << "[GLRenderingFrame] Incomplete framebuffer: 0x"
                      << std::hex << framebufferStatus << std::dec << '\n';

        // Neither FBO attachment may remain bound as a source texture.
        glBindTexture(GL_TEXTURE_2D, 0);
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
        // Leave SOFA-owned texture bindings and the active texture unit
        // untouched. A blanket glBindTexture(..., 0) at frame startup loses
        // textures in legacy renderers that bind during initialization.
        // The only texture we must detach is a framebuffer attachment being
        // simultaneously used as a sampling source (undefined feedback).
        GLint boundTexture = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &boundTexture);
        if (boundTexture == static_cast<GLint>(m_imageTexture) ||
            boundTexture == static_cast<GLint>(m_depthBuff))
            glBindTexture(GL_TEXTURE_2D, 0);

        glViewport(0, 0,
                   static_cast<GLsizei>(m_viewportSize[0]),
                   static_cast<GLsizei>(m_viewportSize[1]));

        // Sampling filters were set during initVisual; no per-frame change
        // is needed, and in particular we must not bind the FBO color image.
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

        glClearColor(d_backgroundColor.getValue()[0],
                     d_backgroundColor.getValue()[1],
                     d_backgroundColor.getValue()[2],
                     1);

        // Full-viewport clear must not inherit scissor/write masks or an
        // obsolete clear depth from the preceding scene/ImGui render pass.
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glClearDepth(1.0);
        glStencilMask(0xff);
        glClearStencil(0);

        glClear(GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT |
                GL_STENCIL_BUFFER_BIT);

        const size_t count =
            size_t(int(m_viewportSize[0])) *
            size_t(int(m_viewportSize[1]));

        m_pickStencil.assign(count, 0);
        m_selectedMask.assign(count, 0);

        m_visual_flags.selectionMaskPass = false;
        m_visual_flags.shadowPass = false;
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

        // categories hidden by the camera, for this view only and for this frame (Lilian, 17/11/2026)
        auto* display = m_visual_flags.get<ModelDisplayFlags>();
        std::vector<std::string> hidden;
        if (auto* camera = dynamic_cast<const CameraHiddenCategories*>(m_camera)) hidden = camera->hiddenCategories();
        const ModelCategoryOverrides savedCategories = display->d_categories.getValue();
        if (!hidden.empty()) {
            ModelCategoryOverrides categories = savedCategories;
            for (const auto& name : hidden) categories.values[name] = false;
            display->d_categories.setValue(categories);
        }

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

        // Optional multi-light shadow maps are rendered only after the
        // normal scene/picking stencil has been saved. The shader composes
        // the resulting shadows into the original color attachment without
        // overwriting scene depth or the selection/picking buffer.
        m_shadowRenderer.render(
            &m_visual_flags, m_frameBuff, m_imageTexture, m_depthBuff,
            static_cast<int>(m_viewportSize[0]),
            static_cast<int>(m_viewportSize[1]),
            m_modelview, m_projection,
            GLContext::getGlContext()->getBBox());

        // No later rendering is allowed to alter picking information.
        glStencilMask(0x00);
        glDisable(GL_STENCIL_TEST);

        if (!hidden.empty()) display->d_categories.setValue(savedCategories);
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

        if (auto * tool = dynamic_cast<ViewportInteraction *>(m_interaction)) {
            const auto size = ImGui::GetWindowSize();
            const int viewport[4] = {0,0,int(size.x),int(size.y)};
            tool->setInteractionView(m_modelview,m_projection,viewport);
            tool->drawInView();
        }

        // Derive the outline from PASS 1's saved, depth-tested picking IDs.
        // A second GLContext::draw() was replaying shaders, textures and
        // renderer-side state on selection, corrupting the next color pass.
        // Do not draw objects again (or clear/reuse the stencil attachment).
        std::vector<unsigned char> selectedById(m_pickModels.size(), 0);
        for (size_t i = 0; i < m_pickModels.size(); ++i) {
            auto* model = m_pickModels[i];
            if (model && !model->isEmpty() &&
                model->d_show.getValue() && model->isSelected())
                selectedById[i] = 1;
        }
        m_selectedMask = selectedIdMask(m_pickStencil, selectedById);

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
            (ImGui::GetIO().KeyAlt || ImGui::GetIO().KeyCtrl) &&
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
        if (c != m_interaction) m_interactionLeftDrag = false;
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
            ImGui::IsKeyDown(ImGuiKey_RightCtrl)) {
            if (m_interaction) {
                m_interactionLeftDrag = true;
                m_interaction->mouseLeftPressed(x, y);
            }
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
        if (m_interactionLeftDrag) {
            if (m_interaction)
                m_interaction->mouseLeftReleased();
        }
        else {
            if (m_camera)
                m_camera->mouseLeftReleased();
        }
        m_interactionLeftDrag = false;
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
        if (m_interactionLeftDrag || ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
            ImGui::IsKeyDown(ImGuiKey_RightCtrl)) {
            if (m_interaction)
                m_interaction->mouseMoveEvent(x, y);
        }
        else {
            if (m_camera)
                m_camera->mouseMoveEvent(x, y);
        }
    }

    bool isHovered() const { return m_hovered; }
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

    // Differential camera projection of an intrinsic WORLD axis. This does
    // not project a distant endpoint (which could cross the eye/near plane
    // and make an axis appear to flip). The derivative of clip.xy/clip.w at
    // the selected pivot always gives the local positive world direction.
    bool projectWorldAxis(const Vec3d& pivot, int axis,
                          ImVec2& screenDirection,
                          double& worldUnitsPerPixel) const
    {
        if (axis < 0 || axis >= 3 ||
            m_viewportSize[0] <= 0 || m_viewportSize[1] <= 0 ||
            m_imageRectSize.x <= 0 || m_imageRectSize.y <= 0)
            return false;

        const double point[4] = {pivot[0], pivot[1], pivot[2], 1.0};
        const double direction[4] = {
            axis == 0 ? 1.0 : 0.0,
            axis == 1 ? 1.0 : 0.0,
            axis == 2 ? 1.0 : 0.0, 0.0
        };
        const auto multiply = [](const GLdouble* matrix, const double* v,
                                 double* out) {
            for (int row = 0; row < 4; ++row)
                out[row] = matrix[row] * v[0] +
                           matrix[row + 4] * v[1] +
                           matrix[row + 8] * v[2] +
                           matrix[row + 12] * v[3];
        };

        double viewPoint[4], viewAxis[4], clipPoint[4], clipAxis[4];
        multiply(m_modelview, point, viewPoint);
        multiply(m_modelview, direction, viewAxis);
        multiply(m_projection, viewPoint, clipPoint);
        multiply(m_projection, viewAxis, clipAxis);
        const double w = clipPoint[3];
        if (!std::isfinite(w) || w <= 1.0e-9) return false;

        const double invW2 = 1.0 / (w * w);
        const double pixelX = 0.5 * m_imageRectSize.x *
            (clipAxis[0] * w - clipPoint[0] * clipAxis[3]) * invW2;
        const double pixelY = -0.5 * m_imageRectSize.y *
            (clipAxis[1] * w - clipPoint[1] * clipAxis[3]) * invW2;
        const double length = std::hypot(pixelX, pixelY);
        if (!std::isfinite(length) || length < 1.0e-6) return false;

        screenDirection = ImVec2(float(pixelX / length),
                                 float(pixelY / length));
        worldUnitsPerPixel = 1.0 / length;
        return std::isfinite(worldUnitsPerPixel);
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

    const std::string& shadowError() const {
        return m_shadowRenderer.error();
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
    GLShadowRenderer m_shadowRenderer;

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
    bool m_interactionLeftDrag = false;

    Vec2d m_viewportSize;

    bool m_hovered;

    double m_rendering_factor;

    void set_rendering_factor(double d)
    {
        m_rendering_factor = d;
    }
};


}
