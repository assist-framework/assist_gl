#pragma once

#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/visual/VisualTool.h>
#include <assist/core/model/links/Params.h>

namespace assist::gl {

// A single InteractionFactory option beside SofaSpring. This selects the
// manipulation mode; the selected visual model's VisualTool mixin determines
// which operations its geometry actually supports (no capability registry).
class MoveObjectInteraction final : public BaseInteraction, public core::ParamsContainer {
public:
    using Mode = VisualTool::Mode;

    std::string getClassName() const override { return "Move Object"; }
    Iterable<core::BaseParams> getInteractionParams() const override { return getParams(); }
    size_t getInteractionId() const override { return reinterpret_cast<size_t>(this); }

    Mode mode() const { return m_mode; }
    void setMode(Mode mode) {
        if (mode == Mode::None || mode == Mode::Translate ||
            mode == Mode::Rotate || mode == Mode::Scale)
            m_mode = mode;
    }

private:
    Mode m_mode = Mode::Translate;
};

} // namespace assist::gl
