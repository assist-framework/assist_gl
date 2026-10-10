#include <assist/gl/menu/GLModelInsight.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/inspector/InspectorTabs.h>
#include <assist/visual/inspector/DataInspector.h>
#include <assist/visual/navigation/NavigationRow.h>

#include <algorithm>
#include <memory>
#include <cmath>
#include <cstring>
#include <string>

namespace assist::gl {

// The ImGui-side adapter depends on both assist_gl and assist_imgui. The
// renderer-side BaseVisualModel retains its existing getChilds() API without
// acquiring an ImGui dependency or a SOFA-specific hierarchy provider.
class GLHierarchyAdapter final : public visual::ImGuiHierarchyNode {
public:
    explicit GLHierarchyAdapter(BaseVisualModel* visual) : m_visual(visual) {}

    BaseVisualModel* visualModel() const { return m_visual; }
    core::InternalDataOwner* owner() const {
        auto* owned = dynamic_cast<OwnerVisualModel*>(m_visual);
        return owned ? owned->getOwner() : nullptr;
    }
    core::BaseNode* model() const {
        return dynamic_cast<core::BaseNode*>(owner());
    }

    const void* hierarchyId() const override {
        if (auto* o = owner()) return o;
        return m_visual;
    }
    std::string hierarchyName() const override {
        if (auto* o = dynamic_cast<core::BaseNode*>(owner())) return o->getName();
        const char* name = m_visual ? m_visual->getName() : nullptr;
        return name ? name : "";
    }
    std::string hierarchyType() const override {
        return m_visual ? m_visual->getClassName() : "";
    }
    std::vector<visual::ImGuiHierarchyNode*> hierarchyChildren() const override {
        m_children.clear();
        std::vector<visual::ImGuiHierarchyNode*> children;
        if (!m_visual) return children;
        for (auto* child : m_visual->getChilds()) {
            if (!child || child->getClassName() == "RequiredPlugin") continue;
            m_children.emplace_back(new GLHierarchyAdapter(child));
            children.push_back(m_children.back().get());
        }
        return children;
    }
    bool hierarchyVisible() const override {
        return m_visual && m_visual->d_show.getValue();
    }
    void setHierarchyVisible(bool visible) override {
        if (m_visual) m_visual->d_show.setValue(visible);
    }
    bool hierarchyIsBlock() const override {
        if (dynamic_cast<core::ContainerContext*>(model())) return true;
        return m_visual && m_visual->hasChild();
    }

private:
    BaseVisualModel* m_visual = nullptr;
    // Temporary wrappers: each parent owns its own child adapters for one
    // recursion. Persistent identity is the underlying model/visual owner.
    mutable std::vector<std::unique_ptr<GLHierarchyAdapter>> m_children;
};

int GLModelInsightInt = GLMenu::addMenu<GLModelInsight>(0);

namespace {

bool hasVisualTab(const visual::InspectorContext& context) {
    const auto* visual_model = static_cast<const BaseVisualModel*>(context.view_object);
    return visual_model && !visual_model->isEmpty();
}

void drawVisualTab(const visual::InspectorContext& context) {
    auto* visual_model = static_cast<BaseVisualModel*>(context.view_object);
    if (!visual_model) return;
    ImGui::TextUnformatted(visual_model->getName());
    ImGui::SameLine();
    ImGui::TextDisabled("%s", visual_model->getGlClassName().c_str());
    ImGui::Separator();
    visual::draw_inspector_params(visual_model);
}

int visual_inspector_registration = visual::register_inspector_tab(
    "opengl", "Visual Model", &hasVisualTab, &drawVisualTab);

} // namespace

namespace {

inline const char * safeName(const char * name, const char * fallback = "<unnamed>")
{
    return name && *name ? name : fallback;
}

template<class NODE, class DATA>
static inline void drawParam(NODE * /*node*/, DATA * params)
{
    if (!params) return;

    ImGuiID id = (size_t) params;
    ImGui::BeginChild(id,
                      ImVec2(0, 0),
                      ImGuiChildFlags_AutoResizeY |
                      ImGuiChildFlags_Borders |
                      ImGuiChildFlags_FrameStyle);

    const bool opened = ImGui::TreeNodeEx("", 0);
    ImGui::SameLine();
    visual::save_status_controller(params, params->getName());

    if (opened) {
        auto widget = visual::get_widget(params);
        if (widget) widget->draw();
        ImGui::TreePop();
    }

    ImGui::EndChild();
}

void draw_task(core::TaskNode::SPtr task)
{
    for (auto p : task->getParams())
        drawParam(task.get(), p);
}

void draw_data(core::BaseDataNode::SPtr data)
{
    ImGui::PushID(data.get());
    ImGui::BeginChild("##DataChild",
                      ImVec2(0, 0),
                      ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders);
    ImGui::Text("Value");

    auto widget = visual::get_widget(data.get());
    if (widget) widget->draw();

    ImGui::EndChild();
    ImGui::PopID();

    for (auto p : data->getParams())
        drawParam(data.get(), p);
}

} // namespace

int draw_tree_fact = visual::TreeViewFactory::add<gl::BaseVisualModel>([](gl::BaseVisualModel * node) {
    std::string name = node->getClassName() + " visual model";
    if (ImGui::TreeNodeEx(name.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGuiID id = (size_t) node;
        ImGui::BeginChild(id,
                          ImVec2(0, 0),
                          ImGuiChildFlags_AutoResizeY |
                          ImGuiChildFlags_Borders |
                          ImGuiChildFlags_FrameStyle);
        ImGui::Text("VisualParams");
        ImGui::Separator();
        for (auto p : node->getParams())
            drawParam(node, p);
        ImGui::EndChild();
        ImGui::TreePop();
    }

    // Keep the historical registered inspector behavior for popups and callers
    // outside GLModelInsight. The Model/Visual Model tabs below deliberately
    // separate both objects and therefore do not use this owner recursion.
    if (auto o = dynamic_cast<OwnerVisualModel *>(node)) {
        ImGui::Separator();
        visual::TreeViewFactory::invoke(o->getOwner());
    }
});

void GLModelInsight::DrawEye(ImDrawList * dl,
                             const ImVec2 & min,
                             const ImVec2 & max,
                             bool visible,
                             ImU32 color)
{
    if (!visible)
        color = IM_COL32(128, 128, 128, 255);

    const ImVec2 c = (min + max) * 0.5f;
    const float w = (max.x - min.x) * 0.42f;
    const float h = (max.y - min.y) * 0.28f;
    const float pupil = w * 0.35f;

    dl->PathClear();
    const int seg = 26;
    for (int i = 0; i <= seg; ++i) {
        const float t = (float)i / seg * IM_PI * 2.0f;
        const float x = c.x + cosf(t) * w;
        const float y = c.y + sinf(t) * h;
        dl->PathLineTo(ImVec2(x, y));
    }
    dl->PathStroke(color, ImDrawFlags_Closed, 2.0f);

    if (visible)
        dl->AddCircleFilled(c, pupil, color);
    else
        dl->AddLine(min, max, color, 2.0f);
}

bool GLModelInsight::isRealVisualModel(BaseVisualModel * model)
{
    return model && !model->isEmpty();
}

bool GLModelInsight::isDisplayable(const visual::ImGuiHierarchyNode& entry, const std::string& filter)
{
    return visual::hierarchy_matches(entry, filter);
}

void GLModelInsight::draw_menu()
{
    syncSelectionFromOpenGL();

    if (m_height == 0.0f)
        m_height = std::max(200.0f, ImGui::GetContentRegionAvail().y - m_bottom_height - 5.0f);

    const bool has_selection = m_selected_model || m_selected_visual || m_selected_external_identity;

    if (!has_selection) {
        ImGui::BeginChild("GLModelInsight", ImGui::GetContentRegionAvail(), true);
        showNavigation();
        ImGui::EndChild();
        return;
    }

    const float available = ImGui::GetContentRegionAvail().y;
    if (available > 0.0f) {
        const float usable = std::max(0.0f, available - 5.0f);
        if (m_height + m_bottom_height > usable && usable > 0.0f) {
            const float ratio = (m_height + m_bottom_height) > 0.0f
                              ? m_height / (m_height + m_bottom_height)
                              : 0.6f;
            m_height = usable * ratio;
            m_bottom_height = usable - m_height;
        }
    }

    visual::Splitter("##Selection_Splitter",
                     false,
                     4.0f,
                     &m_height,
                     &m_bottom_height,
                     160.0f,
                     100.0f);

    m_bottom_height = std::max(100.0f, ImGui::GetContentRegionAvail().y - m_height - 5.0f);

    ImGui::BeginChild("GLModelInsight",
                      ImVec2(ImGui::GetContentRegionAvail().x - 5.0f, m_height),
                      true,
                      ImGuiWindowFlags_HorizontalScrollbar);
    showNavigation();
    ImGui::EndChild();

    ImGui::BeginChild("WidgetInsight",
                      ImVec2(ImGui::GetContentRegionAvail().x - 5.0f, m_bottom_height),
                      true,
                      ImGuiWindowFlags_HorizontalScrollbar);
    showSelection();
    ImGui::EndChild();
}

void GLModelInsight::syncSelectionFromOpenGL()
{
    auto * gl_context = GLContext::getGlContext();
    if (!gl_context) return;

    BaseVisualModel * selected = gl_context->selectedModel();
    if (selected == m_last_gl_selection) return;

    BaseVisualModel * previous = m_last_gl_selection;
    m_last_gl_selection = selected;

    if (selected) {
        m_selected_external_identity = nullptr;
        m_selected_external = {};
        m_selected_visual = selected;
        m_selected_model = nullptr;
        if (auto * owner = dynamic_cast<OwnerVisualModel *>(selected)) {
            if (auto * node = dynamic_cast<core::BaseNode *>(owner->getOwner()))
                m_selected_model = node;
        }
        return;
    }

    // A background Alt-click cleared the OpenGL selection. Clear the matching
    // inspector selection too, but keep an explicitly selected model-only node.
    if (m_selected_visual == previous) {
        bool selected_model_owned_previous = false;
        if (previous) {
            if (auto * owner = dynamic_cast<OwnerVisualModel *>(previous))
                selected_model_owned_previous = owner->getOwner() == m_selected_model;
        }

        m_selected_visual = nullptr;
        if (selected_model_owned_previous)
            m_selected_model = nullptr;
    }
}

void GLModelInsight::selectObject(core::BaseNode * node, BaseVisualModel * visual)
{
    m_selected_model = node;
    m_selected_visual = isRealVisualModel(visual) ? visual : nullptr;
    m_selected_external_identity = nullptr;
    m_selected_external = {};

    if (auto * gl_context = GLContext::getGlContext()) {
        const bool toggle = ImGui::GetIO().KeyShift;

        if (m_selected_visual)
            gl_context->select(m_selected_visual, toggle);
        else if (!toggle)
            gl_context->select(nullptr, false);

        m_last_gl_selection = gl_context->selectedModel();
    }
}

void GLModelInsight::showObject(const visual::ImGuiHierarchyNode& entry, const std::string & filter)
{
    if (!entry.hierarchyId() || !isDisplayable(entry, filter)) return;
    const auto& glItem = static_cast<const GLHierarchyAdapter&>(entry);
    const std::string name = entry.hierarchyName();
    const std::string type = entry.hierarchyType();

    auto children = entry.hierarchyChildren();
    bool has_visible_children = false;
    for (auto* child : children)
        if (child && isDisplayable(*child, filter)) { has_visible_children = true; break; }

    auto* visual_model = glItem.visualModel();
    auto* real_visual = isRealVisualModel(visual_model) ? visual_model : nullptr;
    auto* model = glItem.model();
    auto* owner = glItem.owner();
    const void* identity = entry.hierarchyId();

    if (m_selected_external_identity == identity && !model) {
        m_selected_external = {nullptr, "opengl", real_visual};
        m_selected_external.data_object = owner;
        m_selected_external.display_name = name;
        m_selected_external.display_type = type;
        visual::resolve_inspector_owner_data(owner, m_selected_external);
    }

    ImGui::PushID(identity);
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
                               ImGuiTreeNodeFlags_OpenOnDoubleClick |
                               ImGuiTreeNodeFlags_DefaultOpen |
                               ImGuiTreeNodeFlags_SpanAvailWidth;
    if ((model && model == m_selected_model) ||
        (m_selected_external_identity && identity == m_selected_external_identity) ||
        (real_visual && real_visual->isSelected()))
        flags |= ImGuiTreeNodeFlags_Selected;
    if (!has_visible_children)
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

    const bool opened = ImGui::TreeNodeEx("##node", flags, "%s", name.c_str());
    visual::draw_navigation_type_label(name.c_str(), type.c_str(), entry.hierarchyIsBlock());
    const bool clicked = ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen();
    const bool double_clicked = ImGui::IsItemClicked() &&
                                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
    if (clicked) {
        if (model) {
            selectObject(model, real_visual);
        } else {
            m_selected_model = nullptr;
            m_selected_visual = nullptr;
            m_selected_external_identity = identity;
            m_selected_external = {nullptr, "opengl", real_visual};
            m_selected_external.data_object = owner;
            m_selected_external.display_name = name;
            m_selected_external.display_type = type;
            visual::resolve_inspector_owner_data(owner, m_selected_external);
            if (auto* gl_context = GLContext::getGlContext()) {
                gl_context->select(nullptr, false);
                m_last_gl_selection = gl_context->selectedModel();
            }
        }
    }

    if (double_clicked && model) {
        if (visual::MainWindow* mw = visual::MainWindow::getActiveWindow()) {
            auto node_wptr = model->getWptr();
            mw->addPopupWidget([node_wptr]() {
                auto live = node_wptr.lock();
                if (!live) return false;
                BaseVisualModel* current = to_gl(live.get());
                if (current && current->isEmpty()) current = nullptr;
                visual::draw_inspector_tabs({live.get(), "opengl", current});
                return true;
            }, name);
        }
    }

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(name.c_str());
        ImGui::TextDisabled("%s", type.c_str());
        if (real_visual)
            ImGui::TextDisabled("Visual: %s", real_visual->getGlClassName().c_str());
        ImGui::EndTooltip();
    }
    ImGui::TableSetColumnIndex(1);
    if (visual_model) {
        const bool visible = entry.hierarchyVisible();
        if (visual::draw_navigation_eye(visible))
            const_cast<visual::ImGuiHierarchyNode&>(entry).setHierarchyVisible(!visible);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
            ImGui::SetTooltip(visible ? "Hide in OpenGL" : "Show in OpenGL");
    } else {
        ImGui::TextDisabled("-");
    }

    if (has_visible_children && opened) {
        for (auto* child : children)
            if (child && isDisplayable(*child, filter)) showObject(*child, filter);
        ImGui::TreePop();
    }
    ImGui::PopID();
}

void GLModelInsight::showNavigation()
{
    ImGui::TextDisabled("Shift+click: multi-select | Alt+click: pick in view");
    ImGui::InputText("Filter", m_filter, sizeof(m_filter));
    const std::string filter = visual::to_lower(m_filter);

    m_selected_external = {};
    if (ImGui::BeginTable("tree",
                          2,
                          ImGuiTableFlags_None)) {
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, 20.0f);

        if (auto * root = core::RootContext::getRootContext()) {
            for (auto* node : root->getNodes())
                showObject(GLHierarchyAdapter(to_gl(node)), filter);
        }

        ImGui::EndTable();
    }

    // Avoid dereferencing a stale external SOFA wrapper after its removal.
    // A hidden selection is cleared as well if it is no longer in the tree.
    if (m_selected_external_identity && !m_selected_external.data_object)
        m_selected_external_identity = nullptr;
}

void GLModelInsight::showSelection()
{
    visual::InspectorContext inspector{m_selected_model, "opengl", m_selected_visual};
    if (m_selected_external_identity && m_selected_external.data_object)
        inspector = m_selected_external;
    visual::draw_inspector_tabs(inspector);
}

} // namespace assist::gl
