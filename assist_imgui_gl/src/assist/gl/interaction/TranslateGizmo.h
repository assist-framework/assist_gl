#pragma once

#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/visual/VisualTool.h>
#include <assist/gl/interaction/TranslationAxisDrag.h>
#include <assist/gl/GLContext.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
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

    // Single-level undo of the last COMMITTED translation, including when
    // the user subsequently changes the selected visual. We never hold a
    // owning pointer: verify the original visual is still in the GL tree
    // before dereferencing it, and let its VisualTool resolve SOFA mappings.
    bool canUndoLastTranslation() const {
        return !m_dragging && m_undoModel && modelStillLive(m_undoModel);
    }

    bool undoLastTranslation() {
        if (!canUndoLastTranslation()) return false;
        BaseVisualModel* target = m_undoModel;
        const Vec3d delta = m_undoTranslation;
        // Consume the slot first: undo is itself an edit, never an entry in
        // the history. It must not be replayed twice on Ctrl+Z key repeat.
        m_undoModel = nullptr;
        m_undoTranslation = Vec3d(0, 0, 0);

        auto* tool = dynamic_cast<VisualTool*>(target);
        if (!tool || !tool->canTransform(Mode::Translate) ||
            !tool->beginTransform(Mode::Translate))
            return false;

        tool->previewTranslation(delta * -1.0);
        tool->endTransform(true);
        return true;
    }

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
            const auto rings = drawSphere(frame, pivot, screenPivot, dl, inImage);
            dl->PopClipRect();
            return handleRotation(frame, selected, tool, pivot, screenPivot,
                                  rings, inImage);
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
    static constexpr float RotationMajorRadius = SphereRadius * 0.94f;
    static constexpr float RotationMinorRadius = SphereRadius * 0.30f;
    static constexpr float RotationHitWidth = 8.0f;

    struct Axis {
        bool available = false;
        ImVec2 direction = ImVec2(0, 0);
        double unitsPerPixel = 0;
        float screenLength = 0.0f; // foreshortened projection of fixed world length
    };

    struct RotationRing {
        bool available = false;
        ImVec2 majorDirection = ImVec2(0, 0);
        ImVec2 minorDirection = ImVec2(0, 0);
        std::array<ImVec2, 65> points{};
        float mouseDistance = std::numeric_limits<float>::infinity();
    };

    std::array<Axis, 3> drawAxes(GLRenderingFrame& frame, const Vec3d& pivot,
                                  const ImVec2& screenPivot, ImDrawList* dl)
    {
        std::array<Axis, 3> axes{};
        // Project a fixed WORLD length, not a constant 78 px screen
        // vector. A world axis aimed at the camera becomes foreshortened
        // (or invisible), as a real 3D axis should. The local perspective
        // derivative avoids extrapolating a tip across the camera plane.
        const double worldLength = std::max(1.0e-5,
            GLContext::getGlContext()->getSimulationSize() * 0.08);
        const std::array<ImU32, 3> colors{
            IM_COL32(238, 80, 70, 255), IM_COL32(75, 220, 116, 255),
            IM_COL32(70, 143, 245, 255)
        };
        const std::array<const char*, 3> labels{"+X", "+Y", "+Z"};
        const std::array<const char*, 3> names{"X", "Y", "Z"};
        const ImVec2 mouse = ImGui::GetMousePos();

        for (int axis = 0; axis < 3; ++axis) {
            ImVec2 projectedDirection;
            double unitsPerPixel = 0.0;
            if (!frame.projectWorldAxis(pivot, axis, projectedDirection, unitsPerPixel))
                continue;
            const double projectedLength = worldLength / unitsPerPixel;
            if (!std::isfinite(projectedLength) || projectedLength < 18.0)
                continue; // looking down that axis: do not invent a direction

            Axis& current = axes[axis];
            current.screenLength = float(std::min(projectedLength, 90.0));
            current.available = true;
            current.direction = projectedDirection;
            current.unitsPerPixel = unitsPerPixel;

            const ImVec2 direction = current.direction;
            const ImVec2 normal(-direction.y, direction.x);
            const float extent = current.screenLength;
            const float headLength = std::min(17.0f, extent * 0.29f);
            const ImVec2 tip(screenPivot.x + direction.x * extent,
                             screenPivot.y + direction.y * extent);
            const ImVec2 base(tip.x - direction.x * headLength,
                              tip.y - direction.y * headLength);

            const ImVec2 relative(mouse.x - screenPivot.x,
                                  mouse.y - screenPivot.y);
            const float along = relative.x * direction.x + relative.y * direction.y;
            const float across = std::abs(relative.x * direction.y -
                                          relative.y * direction.x);
            const bool hovered = !m_dragging && along >= 14.0f &&
                                 along <= extent + 9.0f && across <= 9.0f;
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
                tip.x - direction.x * (headLength + 2.0f),
                tip.y - direction.y * (headLength + 2.0f));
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
            m_previewedTranslation = worldDelta;
            return true;
        }

        if (!inImage || ImGui::GetIO().KeyAlt || ImGui::GetIO().KeyCtrl ||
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
            if (along >= 14.0f &&
                along <= axes[axis].screenLength + 9.0f && across < best) {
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
        m_previewedTranslation = Vec3d(0, 0, 0);
        return true;
    }

    static float distanceToSegment(const ImVec2& point, const ImVec2& a,
                                   const ImVec2& b)
    {
        const float vx = b.x - a.x;
        const float vy = b.y - a.y;
        const float lengthSquared = vx * vx + vy * vy;
        if (lengthSquared <= 1.0e-8f)
            return std::hypot(point.x - a.x, point.y - a.y);
        const float t = std::clamp(
            ((point.x - a.x) * vx + (point.y - a.y) * vy) / lengthSquared,
            0.0f, 1.0f);
        return std::hypot(point.x - (a.x + t * vx),
                          point.y - (a.y + t * vy));
    }

    std::array<RotationRing, 3> drawSphere(
        GLRenderingFrame& frame, const Vec3d& worldPivot,
        const ImVec2& pivot, ImDrawList* dl, bool inImage)
    {
        dl->AddCircleFilled(pivot, SphereRadius,
                            IM_COL32(75, 95, 110, 40), 64);
        dl->AddCircle(pivot, SphereRadius,
                      IM_COL32(225, 230, 235, 225), 64, 2.0f);

        std::array<RotationRing, 3> rings{};
        const ImVec2 mouse = ImGui::GetMousePos();
        int hoveredAxis = -1;
        float closest = RotationHitWidth;

        for (int axis = 0; axis < 3; ++axis) {
            ImVec2 projectedDirection;
            double unitsPerPixel = 0.0;
            if (!frame.projectWorldAxis(worldPivot, axis, projectedDirection,
                                        unitsPerPixel))
                continue;

            auto& ring = rings[axis];
            ring.available = true;
            ring.majorDirection = ImVec2(-projectedDirection.y,
                                          projectedDirection.x);
            ring.minorDirection = projectedDirection;

            // Elliptic projected great-circle outlines: each is a different
            // WORLD axis of the sphere, never an eye-plane-crossing endpoint.
            for (int j = 0; j <= 64; ++j) {
                const float theta = float(6.2831853071795864769 * j / 64.0);
                const float major = std::cos(theta) * RotationMajorRadius;
                const float minor = std::sin(theta) * RotationMinorRadius;
                ring.points[j] = ImVec2(
                    pivot.x + ring.majorDirection.x * major +
                              ring.minorDirection.x * minor,
                    pivot.y + ring.majorDirection.y * major +
                              ring.minorDirection.y * minor);
                if (j > 0)
                    ring.mouseDistance = std::min(
                        ring.mouseDistance,
                        distanceToSegment(mouse, ring.points[j - 1],
                                          ring.points[j]));
            }
            if (!m_dragging && inImage && ring.mouseDistance <= closest) {
                closest = ring.mouseDistance;
                hoveredAxis = axis;
            }
        }

        const std::array<ImU32, 3> colors{
            IM_COL32(238, 80, 70, 225), IM_COL32(75, 220, 116, 225),
            IM_COL32(70, 143, 245, 225)
        };
        const std::array<const char*, 3> names{"X", "Y", "Z"};
        for (int axis = 0; axis < 3; ++axis) {
            const auto& ring = rings[axis];
            if (!ring.available) continue;
            const bool active = m_dragging && m_axis == axis;
            const bool hovered = !m_dragging && hoveredAxis == axis;
            if (active || hovered)
                dl->AddPolyline(ring.points.data(), int(ring.points.size()),
                                IM_COL32(255, 255, 255, 245),
                                ImDrawFlags_None, 6.0f);
            dl->AddPolyline(ring.points.data(), int(ring.points.size()),
                            colors[axis], ImDrawFlags_None,
                            active || hovered ? 3.5f : 2.0f);
        }
        if (hoveredAxis >= 0)
            ImGui::SetTooltip("Rotate around %s: drag the ring",
                              names[hoveredAxis]);

        dl->AddCircleFilled(pivot, 3.0f, IM_COL32(240, 240, 240, 240));
        return rings;
    }

    static double rotationRingAngle(const ImVec2& mouse,
                                    const ImVec2& pivot,
                                    const RotationRing& ring)
    {
        const float dx = mouse.x - pivot.x;
        const float dy = mouse.y - pivot.y;
        const double major =
            (dx * ring.majorDirection.x + dy * ring.majorDirection.y) /
            RotationMajorRadius;
        const double minor =
            (dx * ring.minorDirection.x + dy * ring.minorDirection.y) /
            RotationMinorRadius;
        return std::atan2(minor, major);
    }

    bool handleRotation(GLRenderingFrame& frame, BaseVisualModel* selected,
                        VisualTool* tool, const Vec3d& pivot,
                        const ImVec2& screenPivot,
                        const std::array<RotationRing, 3>& rings, bool inImage)
    {
        if (m_dragging) {
            if (cancelRequested()) { finish(false); return true; }
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { finish(true); return true; }

            const ImVec2 mouse = ImGui::GetMousePos();
            const double dx = mouse.x - m_startMouse.x;
            const double dy = mouse.y - m_startMouse.y;
            if (m_axis >= 0) {
                const double now = rotationRingAngle(
                    mouse, screenPivot, m_activeRotationRing);
                const double angle = std::remainder(
                    now - m_startRotationAngle, 6.2831853071795864769);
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
        if (!inImage || ImGui::GetIO().KeyAlt || ImGui::GetIO().KeyCtrl ||
            !ImGui::IsMouseClicked(ImGuiMouseButton_Left)) return false;

        const ImVec2 mouse = ImGui::GetMousePos();
        const float dx = mouse.x - screenPivot.x, dy = mouse.y - screenPivot.y;
        if (dx*dx + dy*dy > SphereRadius*SphereRadius)
            return false;

        int hitAxis = -1;
        float closest = RotationHitWidth;
        for (int axis = 0; axis < 3; ++axis) {
            if (rings[axis].available &&
                rings[axis].mouseDistance <= closest) {
                closest = rings[axis].mouseDistance;
                hitAxis = axis;
            }
        }
        if (!tool->beginTransform(Mode::Rotate)) return false;

        m_dragging = true;
        m_model = selected;
        m_tool = tool;
        m_axis = hitAxis; // an axis ring, or free arcball inside the sphere
        m_startMouse = mouse;
        m_initialPivot = pivot;
        if (hitAxis >= 0) {
            m_activeRotationRing = rings[hitAxis];
            m_startRotationAngle = rotationRingAngle(
                mouse, screenPivot, m_activeRotationRing);
        }
        return true;
    }

    std::array<Axis, 3> drawScaleHandles(GLRenderingFrame& frame,
                                         const Vec3d& pivot,
                                         const ImVec2& screenPivot, ImDrawList* dl)
    {
        std::array<Axis, 3> axes{};
        // The same fixed WORLD length and foreshortening as translation.
        const double worldLength = std::max(1.0e-5,
            GLContext::getGlContext()->getSimulationSize() * 0.08);
        const std::array<ImU32, 3> colors{
            IM_COL32(238, 80, 70, 255),
            IM_COL32(75, 220, 116, 255),
            IM_COL32(70, 143, 245, 255)
        };
        for (int axis = 0; axis < 3; ++axis) {
            ImVec2 direction;
            double unitsPerPixel = 0.0;
            if (!frame.projectWorldAxis(pivot, axis, direction, unitsPerPixel))
                continue;
            const double projectedLength = worldLength / unitsPerPixel;
            if (!std::isfinite(projectedLength) || projectedLength < 18.0)
                continue;
            Axis& a = axes[axis];
            a.available = true;
            a.direction = direction;
            a.unitsPerPixel = unitsPerPixel;
            a.screenLength = float(std::min(projectedLength, 90.0));
            const ImVec2 end(screenPivot.x + a.direction.x * a.screenLength,
                             screenPivot.y + a.direction.y * a.screenLength);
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
        if (!inImage || ImGui::GetIO().KeyAlt || ImGui::GetIO().KeyCtrl ||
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
            if (along >= axes[axis].screenLength - 12.0f &&
                along <= axes[axis].screenLength + 12.0f &&
                across <= 12.0f) {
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

    static bool modelStillLive(BaseVisualModel* target)
    {
        if (!target) return false;
        bool live = false;
        GLContext::getGlContext()->visitModels(
            [&](BaseVisualModel* model) { if (model == target) live = true; });
        return live;
    }

    bool stillLive() const { return modelStillLive(m_model); }

    void finish(bool commit)
    {
        if (m_dragging && m_tool && stillLive()) {
            m_tool->endTransform(commit);
            if (commit && m_mode == Mode::Translate &&
                (m_previewedTranslation[0] != 0.0 ||
                 m_previewedTranslation[1] != 0.0 ||
                 m_previewedTranslation[2] != 0.0)) {
                m_undoModel = m_model;
                m_undoTranslation = m_previewedTranslation;
            }
        }
        m_dragging = false;
        m_model = nullptr;
        m_tool = nullptr;
        m_axis = -1;
        m_previewedTranslation = Vec3d(0, 0, 0);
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
    RotationRing m_activeRotationRing;
    double m_startRotationAngle = 0.0;
    Vec3d m_previewedTranslation = Vec3d(0, 0, 0);
    BaseVisualModel* m_undoModel = nullptr; // non-owning; always liveness-checked
    Vec3d m_undoTranslation = Vec3d(0, 0, 0);
};

} // namespace assist::gl
