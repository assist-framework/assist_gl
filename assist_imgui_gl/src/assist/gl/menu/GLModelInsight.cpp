#include <assist/gl/menu/GLModelInsight.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/type/Vec.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

namespace assist::gl {

int GLModelInsightInt = GLMenu::addMenu<GLModelInsight>(0);

// Visual state for the Data save toggle.  Keeping the colours in an ASSIST
// InternalData makes them part of the usual internal-data/AST persistence
// mechanism instead of baking UI colours into this menu.  Keep the type in the
// named assist::gl namespace so its serialized class name stays stable.
class GLModelInsightDataStyle : public core::InternalData {
public:
    Params<Vec4f> d_saved_color;
    Params<Vec4f> d_not_saved_color;
    Params<Vec4f> d_hover_color;

    GLModelInsightDataStyle()
        : d_saved_color(_init(Vec4f(0.20f, 0.78f, 0.32f, 1.0f),
                              "savedDataColor",
                              "Color of the Data save-status dot when the Data is saved."))
        , d_not_saved_color(_init(Vec4f(0.85f, 0.20f, 0.20f, 1.0f),
                                  "notSavedDataColor",
                                  "Color of the Data save-status dot when NO_SAVE is set."))
        , d_hover_color(_init(Vec4f(1.0f, 0.55f, 0.10f, 1.0f),
                              "hoverDataColor",
                              "Color of the Data save-status dot while it is hovered or pressed."))
    {}
};

namespace {

inline const char * safeName(const char * name, const char * fallback = "<unnamed>")
{
    return name && *name ? name : fallback;
}

GLModelInsightDataStyle * dataStyle()
{
    auto * root = core::RootContext::getRootContext();
    return root ? root->internalData().get_or_create<GLModelInsightDataStyle>() : nullptr;
}

ImVec4 toImGuiColor(const Vec4f & c)
{
    return ImVec4(c[0], c[1], c[2], c[3]);
}

ImVec4 dataSavedColor()
{
    if (auto * style = dataStyle())
        return toImGuiColor(style->d_saved_color.getValue());
    return ImVec4(0.20f, 0.78f, 0.32f, 1.0f);
}

ImVec4 dataNotSavedColor()
{
    if (auto * style = dataStyle())
        return toImGuiColor(style->d_not_saved_color.getValue());
    return ImVec4(0.85f, 0.20f, 0.20f, 1.0f);
}

ImVec4 dataHoverColor()
{
    if (auto * style = dataStyle())
        return toImGuiColor(style->d_hover_color.getValue());
    return ImVec4(1.0f, 0.55f, 0.10f, 1.0f);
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

    const bool saved = !params->hasFlag(core::BaseData::NO_SAVE);

    if (ImGui::TreeNodeEx("", 0)) {
        ImGui::SameLine();
        const ImVec4 color = ImGui::GetStyleColorVec4(saved ? ImGuiCol_Text : ImGuiCol_TextDisabled);
        ImGui::TextColored(color, "%s", params->getName());
        if (ImGui::IsItemClicked()) {
            if (saved) params->addFlag(core::BaseData::NO_SAVE);
            else params->delFlag(core::BaseData::NO_SAVE);
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetTooltip(saved ? "Saved in scene - click to disable saving"
                                    : "Not saved in scene - click to enable saving");
        }

        auto widget = visual::get_widget(params);
        if (widget) widget->draw();

        ImGui::TreePop();
    } else {
        ImGui::SameLine();
        const ImVec4 color = ImGui::GetStyleColorVec4(saved ? ImGuiCol_Text : ImGuiCol_TextDisabled);
        ImGui::TextColored(color, "%s", params->getName());
        if (ImGui::IsItemClicked()) {
            if (saved) params->addFlag(core::BaseData::NO_SAVE);
            else params->delFlag(core::BaseData::NO_SAVE);
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetTooltip(saved ? "Saved in scene - click to disable saving"
                                    : "Not saved in scene - click to enable saving");
        }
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

bool GLModelInsight::matchesFilter(core::BaseNode * node, const std::string & filter)
{
    if (!node) return false;
    if (filter.empty()) return true;

    const std::string name = visual::to_lower(safeName(node->getName(), ""));
    const std::string class_name = visual::to_lower(node->getClassName());
    return name.find(filter) != std::string::npos ||
           class_name.find(filter) != std::string::npos;
}

bool GLModelInsight::isDisplayable(core::BaseNode * node, const std::string & filter)
{
    if (!node) return false;
    if (matchesFilter(node, filter)) return true;

    if (auto * context = dynamic_cast<core::ContainerContext *>(node)) {
        for (auto * child : context->getNodes()) {
            if (isDisplayable(child, filter)) return true;
        }
    }
    return false;
}

void GLModelInsight::draw_menu()
{
    syncSelectionFromOpenGL();

    if (m_height == 0.0f)
        m_height = std::max(200.0f, ImGui::GetContentRegionAvail().y - m_bottom_height - 5.0f);

    const bool has_selection = m_selected_model || m_selected_visual;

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
        m_selected_visual = selected;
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

    if (auto * gl_context = GLContext::getGlContext()) {
        const bool toggle = ImGui::GetIO().KeyShift;

        if (m_selected_visual)
            gl_context->select(m_selected_visual, toggle);
        else if (!toggle)
            gl_context->select(nullptr, false);

        m_last_gl_selection = gl_context->selectedModel();
    }
}

void GLModelInsight::showObject(core::BaseNode * node, const std::string & filter)
{
    if (!node || !isDisplayable(node, filter)) return;

    ImGui::PushID(node);
    ImGui::TableNextRow();
    ImGui::TableNextColumn();

    auto * context = dynamic_cast<core::ContainerContext *>(node);
    bool has_displayable_child = false;
    if (context) {
        for (auto * child : context->getNodes()) {
            if (isDisplayable(child, filter)) {
                has_displayable_child = true;
                break;
            }
        }
    }

    BaseVisualModel * visual_model = to_gl(node);
    BaseVisualModel * real_visual = isRealVisualModel(visual_model) ? visual_model : nullptr;

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
                               ImGuiTreeNodeFlags_OpenOnDoubleClick |
                               ImGuiTreeNodeFlags_DefaultOpen;

    if (node == m_selected_model || (real_visual && real_visual->isSelected()))
        flags |= ImGuiTreeNodeFlags_Selected;

    if (!has_displayable_child)
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

    const bool opened = ImGui::TreeNodeEx("##node", flags);
    ImGui::SameLine();
    ImGui::TextUnformatted(safeName(node->getName()));

    bool clicked = ImGui::IsItemClicked();
    bool double_clicked = clicked && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.55f), "%s", node->getClassName().c_str());
    clicked = clicked || ImGui::IsItemClicked();
    double_clicked = double_clicked ||
                     (ImGui::IsItemClicked() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left));

    if (clicked)
        selectObject(node, real_visual);

    if (double_clicked && real_visual) {
        if (visual::MainWindow * mw = visual::MainWindow::getActiveWindow()) {
            mw->addPopupWidget([real_visual]() {
                visual::TabViewFactory::invoke(real_visual);
                return true;
            }, real_visual->getName());
        }
    }

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(safeName(node->getName()));
        ImGui::TextDisabled("Model: %s", node->getClassName().c_str());
        if (real_visual)
            ImGui::TextDisabled("Visual: %s", real_visual->getGlClassName().c_str());
        else
            ImGui::TextDisabled("No OpenGL visual model");
        ImGui::EndTooltip();
    }

    ImGui::TableNextColumn();
    if (real_visual) {
        bool visible = real_visual->d_show.getValue();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 size(15.0f, 15.0f);

        if (ImGui::InvisibleButton("##eye", size)) {
            visible = !visible;
            real_visual->d_show.setValue(visible);
        }

        DrawEye(ImGui::GetWindowDrawList(),
                p,
                p + size,
                visible,
                IM_COL32(255, 255, 255, 255));

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
            ImGui::SetTooltip(visible ? "Hide OpenGL visual model" : "Show OpenGL visual model");
    }

    if (has_displayable_child && opened) {
        for (auto * child : context->getNodes())
            showObject(child, filter);
        ImGui::TreePop();
    }

    ImGui::PopID();
}

void GLModelInsight::showNavigation()
{
    ImGui::TextDisabled("Shift+click: multi-select | Alt+click: pick in view");
    ImGui::InputText("Filter", m_filter, sizeof(m_filter));
    const std::string filter = visual::to_lower(m_filter);

    if (ImGui::BeginTable("tree",
                          2,
                          ImGuiTableFlags_None)) {
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, 20.0f);

        if (auto * root = core::RootContext::getRootContext()) {
            for (auto * node : root->getNodes())
                showObject(node, filter);
        }

        ImGui::EndTable();
    }
}

void GLModelInsight::showSelection()
{
    if (!ImGui::BeginTabBar("##GLModelInsightTabs"))
        return;

    if (m_selected_model && ImGui::BeginTabItem("Model")) {
        drawModelTab();
        ImGui::EndTabItem();
    }

    if (isRealVisualModel(m_selected_visual) && ImGui::BeginTabItem("Visual Model")) {
        drawVisualModelTab();
        ImGui::EndTabItem();
    }

    ImGui::EndTabBar();
}

void GLModelInsight::drawModelTab()
{
    if (!m_selected_model) return;

    ImGui::TextUnformatted(safeName(m_selected_model->getName()));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", m_selected_model->getClassName().c_str());
    ImGui::Separator();

    drawDataList(m_selected_model, dynamic_cast<core::BaseData *>(m_selected_model));

}

void GLModelInsight::drawVisualModelTab()
{
    if (!isRealVisualModel(m_selected_visual)) return;

    ImGui::TextUnformatted(safeName(m_selected_visual->getName()));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", m_selected_visual->getGlClassName().c_str());
    ImGui::Separator();

    // BaseVisualModel derives from InternalData -> ParamsContainer. Keeping the
    // direct list here avoids the historical OwnerVisualModel recursion and
    // therefore really separates Model and Visual Model in the two tabs.
    drawDataList(m_selected_visual);

}

void GLModelInsight::drawDataList(core::ParamsContainer * container,
                                  core::BaseData * self_data)
{
    bool any = self_data != nullptr;
    if (container && !any) {
        for (auto * param : container->getParams()) {
            if (param && param != self_data) {
                any = true;
                break;
            }
        }
    }

    if (!any) {
        ImGui::TextDisabled("No Data/Params on this object.");
        return;
    }

    // One full-width row per Data.  The arrow is the *only* control that opens
    // the value editor; clicking the coloured name only toggles persistence.
    // This keeps every specialized widget completely lazy/collapsed by default.
    if (self_data)
        drawData(self_data);

    if (container) {
        for (auto * param : container->getParams()) {
            if (!param || param == self_data) continue;
            drawData(param);
        }
    }
}

void GLModelInsight::drawData(core::BaseData * data)
{
    if (!data) return;

    ImGui::PushID(data);

    // Keep the visual presentation deliberately close to a normal ImGui tree:
    // white Data name on the left, one tiny status dot on the far right.  The
    // tree is collapsed by default, and the widget is not even requested until
    // the user explicitly opens this Data.
    const float status_width = ImGui::GetFrameHeight();
    bool opened = false;

    if (ImGui::BeginTable("##data_row", 2,
                          ImGuiTableFlags_SizingStretchProp |
                          ImGuiTableFlags_NoSavedSettings)) {
        ImGui::TableSetupColumn("##data_name", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("##data_status", ImGuiTableColumnFlags_WidthFixed,
                                status_width);
        // Give each Data a subtle full-width band, like the historical menu.
        // Derive it from the active ImGui header colour so it follows the theme
        // instead of introducing another hard-coded UI colour.
        ImGui::TableNextRow(ImGuiTableRowFlags_None, ImGui::GetFrameHeight());
        ImVec4 row_color = ImGui::GetStyleColorVec4(ImGuiCol_Header);
        row_color.w = std::min(row_color.w, 0.34f);
        ImGui::TableSetBgColor(
            ImGuiTableBgTarget_RowBg0,
            ImGui::ColorConvertFloat4ToU32(row_color));

        ImGui::TableSetColumnIndex(0);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 1.f, 1.f));
        opened = ImGui::TreeNodeEx(
            "##data_tree",
            ImGuiTreeNodeFlags_OpenOnArrow |
            ImGuiTreeNodeFlags_OpenOnDoubleClick |
            ImGuiTreeNodeFlags_SpanAvailWidth |
            ImGuiTreeNodeFlags_NoTreePushOnOpen,
            "%s",
            safeName(data->getName(), "<data>"));
        ImGui::PopStyleColor();

        ImGui::TableSetColumnIndex(1);

        const float diameter = std::max(8.0f, ImGui::GetFontSize() * 0.58f);
        const float hit_size = std::max(diameter + 6.0f, ImGui::GetTextLineHeight());
        const float x = ImGui::GetCursorPosX()
                      + std::max(0.0f, (ImGui::GetContentRegionAvail().x - hit_size) * 0.5f);
        ImGui::SetCursorPosX(x);

        bool saved = isSaved(data);
        if (ImGui::InvisibleButton("##save_status", ImVec2(hit_size, hit_size))) {
            toggleSaved(data);
            saved = !saved;
        }

        const ImVec4 dot_color =
            saved ? dataSavedColor() : dataNotSavedColor();

        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
        ImGui::GetWindowDrawList()->AddCircleFilled(
            center,
            diameter * 0.5f,
            ImGui::ColorConvertFloat4ToU32(dot_color),
            16);

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(saved
                ? "Saved in scene - click to set NO_SAVE"
                : "NO_SAVE - click to save this Data");
            ImGui::EndTooltip();
        }

        ImGui::EndTable();
    }

    // Keep the bands visually distinct even when several Data are consecutive.
    ImGui::Dummy(ImVec2(0.0f, 2.0f));

    if (opened) {
        // Safety rule: specialized widgets remain completely lazy.  Merely
        // listing a Data can never instantiate or draw its widget.
        ImGui::Indent(ImGui::GetTreeNodeToLabelSpacing());
        ImGui::PushItemWidth(-1.0f);

        if (auto * widget = visual::get_widget(data)) {
            widget->draw();
        } else {
            const std::string value = data->getValueString();
            if (!value.empty())
                ImGui::TextWrapped("%s", value.c_str());
            else
                ImGui::TextDisabled("No widget/value available.");
        }

        ImGui::PopItemWidth();
        ImGui::Unindent(ImGui::GetTreeNodeToLabelSpacing());
    }

    ImGui::PopID();
}

bool GLModelInsight::isSaved(const core::BaseData * data)
{
    return data && !data->hasFlag(core::BaseData::NO_SAVE);
}

void GLModelInsight::toggleSaved(core::BaseData * data)
{
    if (!data) return;

    if (data->hasFlag(core::BaseData::NO_SAVE))
        data->delFlag(core::BaseData::NO_SAVE);
    else
        data->addFlag(core::BaseData::NO_SAVE);
}

} // namespace assist::gl
