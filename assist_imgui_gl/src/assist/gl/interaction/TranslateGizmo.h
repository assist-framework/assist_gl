#pragma once

#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/visual/VisualTool.h>
#include <assist/gl/interaction/TranslationAxisDrag.h>
#include <assist/gl/GLContext.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace assist::gl {

// One viewer-local overlay for a single Move Object interaction with three
// modes. It captures mouse gestures only on the selected tool's handles,
// and retains capture through dragging outside the image.
class TranslateGizmo {
public:
    using Mode = VisualTool::Mode;

    Mode mode() const { return m_mode; }

    void setMode(Mode mode) {
        if (m_mode == mode) return;
        if (m_dragging) finish(false);
        m_mode = mode;
    }

    bool dragging() const { return m_dragging; }

    bool drawAndHandle(GLRenderingFrame& frame)
    {
        if (m_mode == Mode::None) return false;
        auto* context = GLContext::getGlContext();
        BaseVisualModel* selected = context->selectedModel();
        if (m_dragging && (!stillLive() || selected != m_model)) {
            finish(false);
            return true;
        }

        // The selected BaseVisualModel exposes capabilities by inheritance.
        // No per-renderer registration in InteractionFactory is involved.
        auto* tool = selected ? dynamic_cast<VisualTool*>(selected) : nullptr;
        if (!tool || !tool->canTransform(m_mode)) {
            if (m_dragging) finish(false);
            return false;
        }

        const Vec3d pivot = m_dragging ? m_initialPivot : tool->transformPivot();
        ImVec2 screenPivot;
        if (!frame.projectWorldPoint(pivot, screenPivot)) {
            if (m_dragging) finish(false);
            return false;
        }

        const ImVec2 rectMin = frame.imageRectOrigin();
        const ImVec2 size = frame.imageRectSize();
        const ImVec2 rectMax(rectMin.x + size.x, rectMin.y + size.y);
        const bool inImage = ImGui::IsMouseHoveringRect(rectMin, rectMax);
        auto* dl = ImGui::GetWindowDrawList();
        dl->PushClipRect(rectMin, rectMax, true);

        if (m_mode == Mode::Rotate) {
            drawSphere(frame, pivot, screenPivot, dl);
            dl->PopClipRect();
            return handleRotation(frame, selected, tool, pivot, screenPivot, inImage);
        }

        if (m_mode == Mode::Scale) {
            const auto axes = drawScaleHandles(frame, pivot, screenPivot, dl);
            dl->PopClipRect();
            return handleScale(selected, tool, pivot, screenPivot, axes, inImage);
        }

        const auto axes = drawAxes(frame, pivot, screenPivot, dl);
        dl->PopClipRect();
        return handleTranslation(selected, tool, pivot, screenPivot, axes, inImage);
    }

private:
    static constexpr float SphereRadius = 72.0f;

    struct Axis {
        bool available = false;
        ImVec2 direction = ImVec2(0, 0);
        double unitsPerPixel = 0;
    };

    std::array<Axis, 3> drawAxes(GLRenderingFrame& frame, const Vec3d& pivot,
                                  const ImVec2& screenPivot, ImDrawList* dl)
    {
        std::array<Axis, 3> axes{};
        // Project each POSITIVE world axis through the same camera as the
        // scene, then normalize its screen direction. All handles remain
        // readable in pixels at any camera distance.
        const double scale = std::max(1.0e-5,
            GLContext::getGlContext()->getSimulationSize() * 0.08);
        const std::array<ImU32, 3> colors{
            IM_COL32(238, 80, 70, 255), IM_COL32(75, 220, 116, 255),
            IM_COL32(70, 143, 245, 255)
        };
        const std::array<const char*, 3> labels{"+X", "+Y", "+Z"};
        const std::array<const char*, 3> names{"X", "Y", "Z"};
        const ImVec2 mouse = ImGui::GetMousePos();

        for (int axis = 0; axis < 3; ++axis) {
            Vec3d positive = pivot;
            positive[axis] += scale;
            ImVec2 projected;
            if (!frame.projectWorldPoint(positive, projected)) continue;
            const ImVec2 raw(projected.x - screenPivot.x,
                             projected.y - screenPivot.y);
            const double length = std::hypot(double(raw.x), double(raw.y));
            // If the axis points toward the camera it is not meaningfully
            // draggable in screen space. Avoid an arbitrary fake direction.
            if (length < 3.0) continue;

            Axis& current = axes[axis];
            current.available = true;
            current.direction = ImVec2(float(raw.x / length), float(raw.y / length));
            current.unitsPerPixel = scale / length;

            const ImVec2 direction = current.direction;
            const ImVec2 normal(-direction.y, direction.x);
            const ImVec2 tip(screenPivot.x + direction.x * 78.0f,
                             screenPivot.y + direction.y * 78.0f);
            const ImVec2 base(tip.x - direction.x * 17.0f,
                              tip.y - direction.y * 17.0f);

            const ImVec2 relative(mouse.x - screenPivot.x,
                                  mouse.y - screenPivot.y);
            const float along = relative.x * direction.x + relative.y * direction.y;
            const float across = std::abs(relative.x * direction.y -
                                          relative.y * direction.x);
            const bool hovered = !m_dragging && along >= 14.0f &&
                                 along <= 88.0f && across <= 9.0f;
            const bool active = m_dragging ? m_axis == axis : hovered;

            // Dashed negative half-axis makes both translation directions
            // identifiable. These are purely ImGui overlays: no GL state,
            // depth buffer, stencil, texture or material changes.
            for (int dash = 0; dash < 3; ++dash) {
                const float from = 9.0f + float(dash) * 10.0f;
                const float to = from + 5.0f;
                dl->AddLine(
                    ImVec2(screenPivot.x - direction.x * from,
                           screenPivot.y - direction.y * from),
                    ImVec2(screenPivot.x - direction.x * to,
                           screenPivot.y - direction.y * to),
                    IM_COL32(28, 32, 40, 220), 4.5f);
                dl->AddLine(
                    ImVec2(screenPivot.x - direction.x * from,
                           screenPivot.y - direction.y * from),
                    ImVec2(screenPivot.x - direction.x * to,
                           screenPivot.y - direction.y * to),
                    colors[axis], 2.0f);
            }

            // Dark outline makes the solid shaft and triangular arrow head
            // legible over bright surfaces and textures.
            dl->AddLine(screenPivot, tip, IM_COL32(12, 15, 23, 245),
                        active ? 8.0f : 7.0f);
            dl->AddLine(screenPivot, tip, colors[axis],
                        active ? 5.0f : 3.5f);
            const ImVec2 shadowBase(
                tip.x - direction.x * 19.0f, tip.y - direction.y * 19.0f);
            dl->AddTriangleFilled(
                tip,
                ImVec2(shadowBase.x + normal.x * 10.0f,
                       shadowBase.y + normal.y * 10.0f),
                ImVec2(shadowBase.x - normal.x * 10.0f,
                       shadowBase.y - normal.y * 10.0f),
                IM_COL32(12, 15, 23, 245));
            dl->AddTriangleFilled(
                tip,
                ImVec2(base.x + normal.x * 7.0f, base.y + normal.y * 7.0f),
                ImVec2(base.x - normal.x * 7.0f, base.y - normal.y * 7.0f),
                colors[axis]);

            // Explicit +X/+Y/+Z badges avoid confusing a 2D projection with
            // a camera-relative movement. Labels live just beyond the tip.
            const ImVec2 textSize = ImGui::CalcTextSize(labels[axis]);
            const float stagger = (float(axis) - 1.0f) * 7.0f;
            const ImVec2 center(tip.x + direction.x * 21.0f + normal.x * stagger,
                                tip.y + direction.y * 21.0f + normal.y * stagger);
            const ImVec2 textPos(center.x - textSize.x * 0.5f,
                                 center.y - textSize.y * 0.5f);
            dl->AddRectFilled(
                ImVec2(textPos.x - 5.0f, textPos.y - 3.0f),
                ImVec2(textPos.x + textSize.x + 5.0f,
                       textPos.y + textSize.y + 3.0f),
                IM_COL32(12, 15, 23, 225), 4.0f);
            dl->AddText(textPos, colors[axis], labels[axis]);

            if (hovered)
                ImGui::SetTooltip("Translate on %s: drag toward +%s or -%s",
                                  names[axis], names[axis], names[axis]);
        }

        dl->AddCircleFilled(screenPivot, 7.0f, IM_COL32(12, 15, 23, 240));
        dl->AddCircleFilled(screenPivot, 4.0f, IM_COL32(245, 245, 245, 255));
        return axes;
    }

    bool handleTranslation(BaseVisualModel* selected, VisualTool* tool,
                           const Vec3d& pivot, const ImVec2& screenPivot,
                           const std::array<Axis, 3>& axes, bool inImage)
    {
        if (m_dragging) {
            if (cancelRequested()) { finish(false); return true; }
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { finish(true); return true; }

            const ImVec2 mouse = ImGui::GetMousePos();
            const float dx = mouse.x - m_startMouse.x;
            const float dy = mouse.y - m_startMouse.y;
            Vec3d worldDelta(0, 0, 0);
            worldDelta[m_axis] = projectedAxisDrag(
                dx, dy, m_dragDirection.x, m_dragDirection.y, m_unitsPerPixel);
            m_tool->previewTranslation(worldDelta);
            return true;
        }

        if (!inImage || ImGui::GetIO().KeyAlt ||
            !ImGui::IsMouseClicked(ImGuiMouseButton_Left)) return false;
        const ImVec2 mouse = ImGui::GetMousePos();
        int hitAxis = -1;
        float best = 10.0f;
        for (int axis = 0; axis < 3; ++axis) {
            if (!axes[axis].available) continue;
            const ImVec2 dir = axes[axis].direction;
            const float vx = mouse.x - screenPivot.x;
            const float vy = mouse.y - screenPivot.y;
            const float along = vx * dir.x + vy * dir.y;
            const float across = std::abs(vx * dir.y - vy * dir.x);
            if (along >= 14.0f && along <= 88.0f && across < best) {
                hitAxis = axis;
                best = across;
            }
        }
        if (hitAxis < 0 || !tool->beginTransform(Mode::Translate)) return false;
        m_dragging = true;
        m_model = selected;
        m_tool = tool;
        m_axis = hitAxis;
        m_initialPivot = pivot;
        m_startMouse = mouse;
        m_dragDirection = axes[hitAxis].direction;
        m_unitsPerPixel = axes[hitAxis].unitsPerPixel;
        return true;
    }

    void drawSphere(GLRenderingFrame& frame, const Vec3d& worldPivot,
                    const ImVec2& pivot, ImDrawList* dl)
    {
        dl->AddCircleFilled(pivot, SphereRadius,
                            IM_COL32(75, 95, 110, 40), 64);
        dl->AddCircle(pivot, SphereRadius, IM_COL32(225, 230, 235, 225), 64, 2.0f);

        const std::array<ImU32, 3> colors{
            IM_COL32(238, 80, 70, 225), IM_COL32(75, 220, 116, 225),
            IM_COL32(70, 143, 245, 225)
        };
        const Vec3d center = worldPivot;
        const double worldScale = std::max(1.0e-5,
            GLContext::getGlContext()->getSimulationSize() * 0.08);

        for (int axis = 0; axis < 3; ++axis) {
            Vec3d tip = center;
            tip[axis] += worldScale;
            ImVec2 projected;
            if (!frame.projectWorldPoint(tip, projected)) continue;
            const float vx = projected.x - pivot.x;
            const float vy = projected.y - pivot.y;
            const float norm = std::hypot(vx, vy);
            if (norm < 2.0f) continue;
            // Elliptic projected great-circle outlines: each is a different
            // axis of the sphere; free rotation is available across its face.
            const float ux = vx / norm, uy = vy / norm;
            std::array<ImVec2, 65> polyline{};
            for (int j = 0; j <= 64; ++j) {
                const float theta = float(6.2831853071795864769 * j / 64.0);
                const float major = std::cos(theta) * SphereRadius * 0.94f;
                const float minor = std::sin(theta) * SphereRadius * 0.30f;
                polyline[j] = ImVec2(pivot.x - uy * major + ux * minor,
                                     pivot.y + ux * major + uy * minor);
            }
            dl->AddPolyline(polyline.data(), int(polyline.size()), colors[axis],
                            ImDrawFlags_None, m_dragging && m_axis == axis ? 3.5f : 2.0f);
        }
        dl->AddCircleFilled(pivot, 3.0f, IM_COL32(240, 240, 240, 240));
    }

    bool handleRotation(GLRenderingFrame& frame, BaseVisualModel* selected,
                        VisualTool* tool, const Vec3d& pivot,
                        const ImVec2& screenPivot, bool inImage)
    {
        if (m_dragging) {
            if (cancelRequested()) { finish(false); return true; }
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { finish(true); return true; }

            const ImVec2 mouse = ImGui::GetMousePos();
            const double dx = mouse.x - m_startMouse.x;
            const double dy = mouse.y - m_startMouse.y;
            if (m_axis >= 0) {
                const double start = std::atan2(m_startMouse.y - screenPivot.y,
                                                 m_startMouse.x - screenPivot.x);
                const double now = std::atan2(mouse.y - screenPivot.y,
                                               mouse.x - screenPivot.x);
                const double angle = std::remainder(now - start, 6.2831853071795864769);
                Vec3d axis(0, 0, 0);
                axis[m_axis] = 1.0;
                m_tool->previewRotation(axis, angle);
            } else {
                const double norm = std::hypot(dx, dy);
                if (norm > 0.01) {
                    Vec3d axis = frame.cameraUpWorld() * dx + frame.cameraRightWorld() * dy;
                    const double axisNorm = axis.norm();
                    if (axisNorm > 1.0e-8)
                        m_tool->previewRotation(axis / axisNorm, norm / SphereRadius);
                }
            }
            return true;
        }
        if (!inImage || ImGui::GetIO().KeyAlt ||
            !ImGui::IsMouseClicked(ImGuiMouseButton_Left)) return false;

        const ImVec2 mouse = ImGui::GetMousePos();
        const float dx = mouse.x - screenPivot.x, dy = mouse.y - screenPivot.y;
        if (dx*dx + dy*dy > SphereRadius*SphereRadius || !tool->beginTransform(Mode::Rotate))
            return false;
        m_dragging = true;
        m_model = selected;
        m_tool = tool;
        m_axis = -1;  // free arcball by default
        m_startMouse = mouse;
        m_initialPivot = pivot;
        return true;
    }

    std::array<Axis, 3> drawScaleHandles(GLRenderingFrame& frame,
                                         const Vec3d& pivot,
                                         const ImVec2& screenPivot, ImDrawList* dl)
    {
        std::array<Axis, 3> axes{};
        const double scale = std::max(1.0e-5,
            GLContext::getGlContext()->getSimulationSize() * 0.08);
        const std::array<ImU32, 3> colors{
            IM_COL32(238, 80, 70, 255),
            IM_COL32(75, 220, 116, 255),
            IM_COL32(70, 143, 245, 255)
        };
        for (int axis = 0; axis < 3; ++axis) {
            Vec3d endpoint = pivot;
            endpoint[axis] += scale;
            ImVec2 projected;
            if (!frame.projectWorldPoint(endpoint, projected)) continue;
            const ImVec2 raw(projected.x - screenPivot.x, projected.y - screenPivot.y);
            const double pixelLength = std::hypot(double(raw.x), double(raw.y));
            if (pixelLength < 3.0) continue;
            Axis& a = axes[axis];
            a.available = true;
            a.direction = ImVec2(float(raw.x / pixelLength), float(raw.y / pixelLength));
            a.unitsPerPixel = scale / pixelLength;
            const ImVec2 end(screenPivot.x + a.direction.x * 78.0f,
                             screenPivot.y + a.direction.y * 78.0f);
            dl->AddLine(screenPivot, end, colors[axis], 2.5f);
            dl->AddRectFilled(ImVec2(end.x - 6.0f, end.y - 6.0f),
                              ImVec2(end.x + 6.0f, end.y + 6.0f), colors[axis]);
        }
        dl->AddRectFilled(ImVec2(screenPivot.x - 8.0f, screenPivot.y - 8.0f),
                          ImVec2(screenPivot.x + 8.0f, screenPivot.y + 8.0f),
                          IM_COL32(240, 240, 240, 240));
        return axes;
    }

    bool handleScale(BaseVisualModel* selected, VisualTool* tool,
                     const Vec3d& pivot, const ImVec2& screenPivot,
                     const std::array<Axis, 3>& axes, bool inImage)
    {
        if (m_dragging) {
            if (cancelRequested()) { finish(false); return true; }
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { finish(true); return true; }
            const ImVec2 mouse = ImGui::GetMousePos();
            Vec3d factor(1.0, 1.0, 1.0);
            if (m_axis < 0) {
                const double px = double(mouse.x - m_startMouse.x) -
                                  double(mouse.y - m_startMouse.y);
                const double value = std::exp(std::clamp(px / 220.0, -3.0, 3.0));
                factor = Vec3d(value, value, value);
            } else {
                const double px = projectedAxisDrag(
                    mouse.x - m_startMouse.x, mouse.y - m_startMouse.y,
                    m_dragDirection.x, m_dragDirection.y, 1.0);
                factor[m_axis] = std::exp(std::clamp(px / 110.0, -3.0, 3.0));
            }
            m_tool->previewScale(factor);
            return true;
        }
        if (!inImage || ImGui::GetIO().KeyAlt ||
            !ImGui::IsMouseClicked(ImGuiMouseButton_Left)) return false;
        const ImVec2 mouse = ImGui::GetMousePos();
        const float dx = mouse.x - screenPivot.x;
        const float dy = mouse.y - screenPivot.y;
        int hit = -2;
        if (dx*dx + dy*dy < 13.0f*13.0f) hit = -1; // uniform center
        else for (int axis = 0; axis < 3; ++axis) {
            if (!axes[axis].available) continue;
            const ImVec2 dir = axes[axis].direction;
            const float along = dx * dir.x + dy * dir.y;
            const float across = std::abs(dx * dir.y - dy * dir.x);
            if (along >= 60.0f && along <= 88.0f && across <= 12.0f) {
                hit = axis;
                break;
            }
        }
        if (hit == -2 || !tool->beginTransform(Mode::Scale)) return false;
        m_dragging = true;
        m_model = selected;
        m_tool = tool;
        m_axis = hit;
        m_initialPivot = pivot;
        m_startMouse = mouse;
        if (hit >= 0) m_dragDirection = axes[hit].direction;
        return true;
    }

    bool cancelRequested() const {
        return ImGui::IsKeyPressed(ImGuiKey_Escape) ||
               ImGui::IsMouseClicked(ImGuiMouseButton_Right);
    }

    bool stillLive() const
    {
        bool live = false;
        GLContext::getGlContext()->visitModels(
            [&](BaseVisualModel* model) { if (model == m_model) live = true; });
        return live;
    }

    void finish(bool commit)
    {
        if (m_dragging && m_tool && stillLive())
            m_tool->endTransform(commit);
        m_dragging = false;
        m_model = nullptr;
        m_tool = nullptr;
        m_axis = -1;
    }

    Mode m_mode = Mode::None;
    bool m_dragging = false;
    BaseVisualModel* m_model = nullptr;
    VisualTool* m_tool = nullptr;
    int m_axis = -1;
    Vec3d m_initialPivot = Vec3d(0, 0, 0);
    ImVec2 m_startMouse = ImVec2(0, 0);
    ImVec2 m_dragDirection = ImVec2(0, 0);
    double m_unitsPerPixel = 0;
};

} // namespace assist::gl
