#include <assist/gl/menu/GLModelInsight.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/OpenGlViewer.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/inspector/InspectorTabs.h>
#include <assist/visual/inspector/DataInspector.h>
#include <assist/visual/navigation/NavigationRow.h>

#include <algorithm>
#include <memory>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <string>

namespace assist::gl {

// The ImGui-side adapter depends on both assist_gl and assist_imgui. The
// renderer-side BaseVisualModel retains its existing getChilds() API without
// acquiring an ImGui dependency or a SOFA-specific hierarchy provider.
class GLHierarchyAdapter final : public visual::ImGuiHierarchyNode {
public:
    explicit GLHierarchyAdapter(core::InternalDataOwner* owner)
        : m_owner(owner), m_visual(owner ? to_gl(owner) : nullptr) {}
    explicit GLHierarchyAdapter(BaseVisualModel* visual)
        : m_visual(visual) {
        if (auto* owned = dynamic_cast<OwnerVisualModel*>(visual))
            m_owner = owned->getOwner();
    }

    BaseVisualModel* visualModel() const { return m_visual; }
    core::InternalDataOwner* owner() const { return m_owner; }
    core::BaseNode* model() const { return dynamic_cast<core::BaseNode*>(m_owner); }

    const void* hierarchyId() const override { return m_owner ? static_cast<const void*>(m_owner) : m_visual; }
    std::string hierarchyName() const override {
        if (auto* modelNode = model()) return modelNode->getName();
        if (m_owner) {
            if (auto* wrapped = dynamic_cast<core::BaseConnectableOwner*>(m_owner))
                return wrapped->getName();
        }
        const char* name = m_visual ? m_visual->getName() : nullptr;
        return name ? name : "";
    }
    std::string hierarchyType() const override {
        return m_visual ? m_visual->getClassName() : "";
    }
    std::vector<visual::ImGuiHierarchyNode*> hierarchyChildren() const override {
        m_children.clear();
        std::vector<visual::ImGuiHierarchyNode*> children;
        std::vector<core::InternalDataOwner*> owners;
        if (visual::hierarchy_model_children(m_owner, owners)) {
            for (auto* owner : owners) {
                if (!owner) continue;
                m_children.emplace_back(new GLHierarchyAdapter(owner));
                children.push_back(m_children.back().get());
            }
        } else if (m_visual) {
            // Legacy visual-only subtrees retain their normal renderer path.
            for (auto* child : m_visual->getChilds()) {
                if (!child || child->getClassName() == "RequiredPlugin") continue;
                m_children.emplace_back(new GLHierarchyAdapter(child));
                children.push_back(m_children.back().get());
            }
        }
        return children;
    }
    bool hierarchyVisible() const override {
        return hierarchyCanToggleVisibility() && m_visual->d_show.getValue();
    }
    void setHierarchyVisible(bool visible) override {
        if (hierarchyCanToggleVisibility()) m_visual->d_show.setValue(visible);
    }
    bool hierarchyCanToggleVisibility() const override {
        // EmptyVisualModel preserves model hierarchy but is not a visual model
        // that can actually be drawn; this restores the historical eye policy.
        return m_visual && !m_visual->isEmpty();
    }
    bool hierarchyIsBlock() const override { return !m_children.empty(); }

private:
    core::InternalDataOwner* m_owner = nullptr;
    BaseVisualModel* m_visual = nullptr;
    // Owned transient adapters; identity is the persistent model owner.
    mutable std::vector<std::unique_ptr<GLHierarchyAdapter>> m_children;
};

int GLModelInsightInt = GLMenu::addMenu<GLModelInsight>(1);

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

template<class NODE, class DATA>
static inline void drawParam(NODE * /*node*/, DATA * params)
{
    if (!params) return;

    ImGuiID id = (size_t) params;
    ImGui::BeginChild(id,
                      ImVec2(0, 0),
                      ImGuiChildFlags_AutoResizeY |
                      ImGuiChildFlags_Borders |
                      ImGuiChildFlags_ResizeY |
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

} // namespace

int draw_tree_fact = visual::TreeViewFactory::add<gl::BaseVisualModel>([](gl::BaseVisualModel * node) {
    std::string name = node->getClassName() + " visual model";
    if (ImGui::TreeNodeEx(name.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGuiID id = (size_t) node;
        ImGui::BeginChild(id,
                          ImVec2(0, 0),
                          ImGuiChildFlags_AutoResizeY |
                          ImGuiChildFlags_Borders |
                          ImGuiChildFlags_ResizeY |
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

// Used only on a new viewport selection to expose the selected object's
// ancestors in the navigation tree; avoid re-expanding on every frame.
static bool containsPickedVisual(const visual::ImGuiHierarchyNode& node,
                                  const BaseVisualModel* picked)
{
    if (!picked) return false;
    const auto& item = static_cast<const GLHierarchyAdapter&>(node);
    if (item.visualModel() == picked) return true;
    for (const auto* child : node.hierarchyChildren()) {
        if (child && containsPickedVisual(*child, picked)) return true;
    }
    return false;
}

// The Selection tree belongs to this OpenGL viewport. Compute-only roots and
// overlays disabled in this viewer belong in the graph editor or their own
// specialized viewport, not beside the rendered SOFA scene. Check only the
// root here: traversing the entire SOFA hierarchy on every ImGui frame is
// unnecessary and can be costly for large scenes.
static bool hasVisibleVisual(BaseVisualModel* visual, VisualFlags* flags)
{
    return visual && flags && !visual->isEmpty() && visual->isDrawEnabled(flags);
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
        m_focusNavigation = false;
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
    m_focusNavigation = false;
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
            if (auto * dataOwner = owner->getOwner()) {
                if (auto * node = dynamic_cast<core::BaseNode *>(dataOwner)) {
                    m_selected_model = node;
                } else {
                    // External SOFA objects also have a real owner/inspector:
                    // picking them must not show a Visual Model tab alone.
                    m_selected_external_identity = dataOwner;
                    m_selected_external = {nullptr, "opengl", selected, dataOwner,
                                            {}, {}, {}};
                    visual::resolve_inspector_owner_data(dataOwner, m_selected_external);
                }
            }
        }
        // The menu is drawn one frame after GL picking. Expand ancestors
        // once and reveal the selected row in the left navigation.
        m_focusNavigation = true;
        m_filter[0] = '\0';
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

void GLModelInsight::showObject(const visual::ImGuiHierarchyNode& entry, const std::string& filter)
{
    if (!entry.hierarchyId() || !isDisplayable(entry, filter)) return;
    const auto& item = static_cast<const GLHierarchyAdapter&>(entry);
    const auto children = entry.hierarchyChildren();
    bool hasVisibleChildren = false;
    for (auto* child : children)
        if (child && isDisplayable(*child, filter)) { hasVisibleChildren = true; break; }

    // Refresh external inspection only while its model is still in the tree.
    if (m_selected_external_identity == entry.hierarchyId() && !item.model()) {
        m_selected_external = {nullptr, "opengl", isRealVisualModel(item.visualModel()) ? item.visualModel() : nullptr, {}, {}, {}, {}};
        m_selected_external.data_object = item.owner();
        m_selected_external.display_name = entry.hierarchyName();
        m_selected_external.display_type = entry.hierarchyType();
        visual::resolve_inspector_owner_data(item.owner(), m_selected_external);
    }

    // 'children' owns raw pointers into entry's transient adapter cache.
    // Calling containsPickedVisual(entry, ...) would call
    // entry.hierarchyChildren() a SECOND time, clearing that cache and
    // leaving every pointer in 'children' dangling (selection-time crash).
    // Search from the already-materialized children instead.
    if (m_focusNavigation && hasVisibleChildren) {
        bool containsSelection = false;
        for (const auto* child : children) {
            if (child && containsPickedVisual(*child, m_selected_visual)) {
                containsSelection = true;
                break;
            }
        }
        if (containsSelection)
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);
    }
    const bool opened = visual::draw_navigation_row(
        const_cast<visual::ImGuiHierarchyNode&>(entry), hasVisibleChildren, *this);
    if (m_focusNavigation && item.visualModel() == m_selected_visual)
        ImGui::SetScrollHereY(0.45f);
    if (hasVisibleChildren && opened) {
        for (auto* child : children)
            if (child && isDisplayable(*child, filter)) showObject(*child, filter);
        ImGui::TreePop();
    }
}

bool GLModelInsight::navigationSelected(const visual::ImGuiHierarchyNode& entry) const {
    const auto& item = static_cast<const GLHierarchyAdapter&>(entry);
    auto* visual = item.visualModel();
    auto* model = item.model();
    const void* identity = entry.hierarchyId();
    return (model && model == m_selected_model) ||
           (m_selected_external_identity && identity == m_selected_external_identity) ||
           (visual && !visual->isEmpty() && visual->isSelected());
}

void GLModelInsight::navigationSelect(visual::ImGuiHierarchyNode& entry) {
    auto& item = static_cast<GLHierarchyAdapter&>(entry);
    auto* visual = item.visualModel();
    auto* realVisual = isRealVisualModel(visual) ? visual : nullptr;
    if (auto* model = item.model()) {
        selectObject(model, realVisual);
        return;
    }
    m_selected_model = nullptr;
    m_selected_visual = realVisual;
    m_selected_external_identity = entry.hierarchyId();
    m_selected_external = {nullptr, "opengl", realVisual, {}, {}, {}, {}};
    m_selected_external.data_object = item.owner();
    m_selected_external.display_name = entry.hierarchyName();
    m_selected_external.display_type = entry.hierarchyType();
    visual::resolve_inspector_owner_data(item.owner(), m_selected_external);
    if (auto* glContext = GLContext::getGlContext()) {
        // Selecting an external SOFA visual from the navigation must retain
        // its GL selection, otherwise TranslateGizmo never sees it.
        glContext->select(realVisual, ImGui::GetIO().KeyShift);
        m_last_gl_selection = glContext->selectedModel();
    }
}

void GLModelInsight::navigationOpenInspector(visual::ImGuiHierarchyNode& entry) {
    auto* window = visual::MainWindow::getActiveWindow();
    if (!window) return;
    auto& item = static_cast<GLHierarchyAdapter&>(entry);
    const std::string name = entry.hierarchyName();
    const std::string type = entry.hierarchyType();

    // The owner keeps its visual (including EmptyVisualModel) in InternalData.
    // This gives a weak lifetime token even for BaseNodes outside an Assist
    // ContainerContext, whose getWptr() returns an expired weak_ptr.
    auto* owner = item.owner();
    auto* visual = item.visualModel();
    if (!owner || !visual) return;
    BaseVisualModel::WPtr weakVisual;
    for (auto it = owner->internalData().cbegin(); it != owner->internalData().cend(); ++it) {
        if (it->second.get() == visual) {
            weakVisual = std::dynamic_pointer_cast<BaseVisualModel>(it->second);
            break;
        }
    }

    // Use a stable per-owner popup ID, just as the Node Editor does. Different
    // components may have the same name and must open separate inspectors.
    const std::string title = name + "##GLInspector_" +
                              std::to_string(reinterpret_cast<std::uintptr_t>(owner));
    if (auto* model = item.model()) {
        const auto weakModel = model->getWptr();
        if (weakModel.expired() && weakVisual.expired()) return;
        window->addPopupWidget([weakModel, weakVisual]() {
            auto liveModel = weakModel.lock();
            auto liveVisual = weakVisual.lock();
            auto* model = liveModel.get();
            if (!model && liveVisual) {
                // SOFA wrapper BaseNodes need not belong to an Assist
                // ContainerContext. Recover the model through its live visual.
                auto* wrapped = dynamic_cast<OwnerVisualModel*>(liveVisual.get());
                if (wrapped)
                    model = dynamic_cast<core::BaseNode*>(wrapped->getOwner());
            }
            if (!model) return false;
            BaseVisualModel* current = liveVisual ? liveVisual.get() : to_gl(model);
            if (current && current->isEmpty()) current = nullptr;
            visual::draw_inspector_tabs({model, "opengl", current, {}, {}, {}, {}});
            return true;
        }, title);
        return;
    }

    // Native SOFA objects are not BaseNodes. Their visual/placeholder is held
    // by the owner in InternalData; never retain the temporary hierarchy adapter.
    if (weakVisual.expired()) return;
    window->addPopupWidget([weakVisual, name, type]() {
        auto live = weakVisual.lock();
        if (!live) return false;
        auto* wrapped = dynamic_cast<OwnerVisualModel*>(live.get());
        auto* owner = wrapped ? wrapped->getOwner() : nullptr;
        if (!owner) return false;
        visual::InspectorContext context{nullptr, "opengl",
            live->isEmpty() ? nullptr : live.get(), owner, {}, name, type};
        visual::resolve_inspector_owner_data(owner, context);
        visual::draw_inspector_tabs(context);
        return true;
    }, title);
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
            auto* viewer=getGLViewer();
            auto* flags=viewer ? viewer->getFrame()->getVisualFlags() : nullptr;
            for (auto* node : root->getNodes()) {
                auto* visual=node ? to_gl(node) : nullptr;
                if (!filter.empty() || hasVisibleVisual(visual, flags))
                    showObject(GLHierarchyAdapter(node), filter);
            }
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
    visual::InspectorContext inspector{m_selected_model, "opengl", m_selected_visual, {}, {}, {}, {}};
    // Canvas picking selects the visual model, not a BaseNode. Reconstruct
    // its external owner every draw so Data/Logs/Info are available and the
    // inspector does not silently degrade to Visual Model only.
    if (m_selected_visual && !m_selected_model) {
        if (auto* ownerVisual = dynamic_cast<OwnerVisualModel*>(m_selected_visual)) {
            if (auto* owner = ownerVisual->getOwner()) {
                inspector.data_object = owner;
                inspector.display_name = m_selected_visual->getName();
                inspector.display_type = m_selected_visual->getClassName();
                visual::resolve_inspector_owner_data(owner, inspector);
            }
        }
    }
    if (!m_selected_visual && m_selected_external_identity && m_selected_external.data_object)
        inspector = m_selected_external;
    visual::draw_inspector_tabs(inspector);
}

} // namespace assist::gl
