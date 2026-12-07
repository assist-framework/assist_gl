#include <assist/gl/menu/GLRenderingMenu.h>
#include <assist/gl/GLMenu.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace assist::gl {

namespace {

struct RegisteredRenderingFlag {
    core::InternalData* data = nullptr;
    DisplayFlag* flag = nullptr;
    RenderingMenuEntry menu;
};

struct CategoryNode {
    std::string label;
    std::string path;
    std::vector<std::size_t> controls;
    std::map<std::string, CategoryNode> children;
};

void insertCategory(CategoryNode& root, const std::string& path,
                    std::size_t control)
{
    CategoryNode* node = &root;
    std::size_t first = 0;
    while (first < path.size()) {
        const std::size_t slash = path.find('/', first);
        const std::string label = path.substr(
            first, slash == std::string::npos ? std::string::npos
                                               : slash - first);
        if (!label.empty()) {
            auto [it, inserted] = node->children.try_emplace(label);
            node = &it->second;
            if (inserted) {
                node->label = label;
                node->path = path.substr(0, slash);
            }
        }
        if (slash == std::string::npos) break;
        first = slash + 1;
    }
    if (node != &root) node->controls.push_back(control);
}

void appendSubtreeControls(const CategoryNode& node,
                           std::vector<std::size_t>& controls)
{
    controls.insert(controls.end(), node.controls.begin(), node.controls.end());
    for (const auto& child : node.children)
        appendSubtreeControls(child.second, controls);
}

void drawCategoryNode(const CategoryNode& node,
                      RenderingCategoryRegistry::Controls& controls)
{
    std::vector<std::size_t> subtree;
    appendSubtreeControls(node, subtree);
    if (subtree.empty()) return;

    const bool firstValue = controls[subtree.front()].value();
    const bool mixed = std::any_of(
        subtree.begin() + 1, subtree.end(), [&](std::size_t index) {
            return controls[index].value() != firstValue;
        });

    ImGui::PushID(node.path.c_str());
    bool value = firstValue;
    if (mixed) ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, true);
    if (ImGui::Checkbox("##visible", &value)) {
        for (const std::size_t index : subtree)
            controls[index].setValue(value);
    }
    if (mixed) ImGui::PopItemFlag();
    ImGui::SameLine();

    if (node.children.empty()) {
        ImGui::TextUnformatted(node.label.c_str());
    } else {
        // Expand every registry hierarchy by default, including all SOFA
        // descendants. This changes disclosure state only, never the flags.
        constexpr ImGuiTreeNodeFlags treeFlags =
            ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
        const bool open = ImGui::TreeNodeEx(
            "##category", treeFlags,
            "%s", node.label.c_str());
        if (open) {
            // Keep the principal controls together at the top of ASSIST.
            const bool visualFirst = node.path == "ASSIST" ||
                                     node.path == "SOFA";
            const auto visual = visualFirst
                ? node.children.find("Visual") : node.children.end();
            if (visual != node.children.end())
                drawCategoryNode(visual->second, controls);
            const auto wireframe = node.path == "ASSIST"
                ? node.children.find("Wireframe") : node.children.end();
            if (wireframe != node.children.end())
                drawCategoryNode(wireframe->second, controls);
            for (const auto& child : node.children)
                if ((child.first != "Visual" || !visualFirst) &&
                    (child.first != "Wireframe" || node.path != "ASSIST"))
                    drawCategoryNode(child.second, controls);
            ImGui::TreePop();
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", node.path.c_str());
    ImGui::PopID();
}

void drawCategories(RenderingCategoryRegistry::Controls& controls)
{
    controls.erase(std::remove_if(controls.begin(), controls.end(),
        [](const RenderingCategoryControl& control) {
            return control.path.empty() || !control.value || !control.setValue;
        }), controls.end());

    if (controls.empty()) {
        ImGui::TextDisabled("No visual categories in this scene.");
        return;
    }

    if (ImGui::SmallButton("Show all"))
        for (auto& control : controls) control.setValue(true);
    ImGui::SameLine();
    if (ImGui::SmallButton("Hide all"))
        for (auto& control : controls) control.setValue(false);
    ImGui::SameLine();
    if (ImGui::SmallButton("Defaults"))
        for (auto& control : controls) control.setValue(control.defaultValue);
    ImGui::Separator();

    CategoryNode root;
    for (std::size_t i = 0; i < controls.size(); ++i)
        insertCategory(root, controls[i].path, i);
    for (const auto& child : root.children)
        drawCategoryNode(child.second, controls);

    ImGui::TextDisabled("A disabled category also hides its sub-categories.");
}

void collectModelCategories(ModelDisplayFlags* flags,
                            RenderingCategoryRegistry::Controls& controls)
{
    for (const auto& entry : flags->registeredCategories()) {
        const std::string path = entry.first;
        const bool defaultValue = entry.second;
        controls.push_back({
            path,
            defaultValue,
            [flags, path, defaultValue]() {
                return flags->isDirectlyEnabled(path, defaultValue);
            },
            [flags, path](bool value) { flags->setEnabled(path, value); }
        });
    }
}

void collectGeneralCategories(GeneralFlags* flags,
                              RenderingCategoryRegistry::Controls& controls)
{
    // Keep the global rendering switch available next to the geometry
    // categories.  It remains the same parameter as Display > Wireframe, so
    // the two controls can never diverge.
    controls.push_back({
        "ASSIST/Wireframe",
        false,
        [flags]() { return flags->d_WIREFRAME.getValue(); },
        [flags](bool value) { flags->d_WIREFRAME.setValue(value); }
    });
}

template<class F>
void editLight(LightFlags *flag, unsigned i, F &&fn)
{
    auto &lights = flag->d_scene_lights.beginEdit();
    fn(lights.getLights(i));
    flag->d_scene_lights.endEdit();
}

void normalizeDirection(Vec4f &p)
{
    const float n = std::sqrt(
        p[0] * p[0] +
        p[1] * p[1] +
        p[2] * p[2]);

    if (n > 1e-6f) {
        p[0] /= n;
        p[1] /= n;
        p[2] /= n;
    }
}

void drawSceneSettings(GLRenderingFrame* frame, GeneralFlags* general)
{
    Vec3f background = frame->d_backgroundColor.getValue();
    if (ImGui::ColorEdit3("Background color", background.data(),
                          ImGuiColorEditFlags_NoInputs))
        frame->d_backgroundColor.setValue(background);

    const std::vector<std::string> screenSizes = {
        "Full-size", "Half-size", "Minimum-size"
    };
    unsigned resolution = 0;
    for (unsigned i = 0; i < screenSizes.size(); ++i)
        if (screenSizes[i] == frame->d_resolution.getValue()) resolution = i;
    if (visual::comboSelection(screenSizes, resolution, "Render size") &&
        screenSizes[resolution] != frame->d_resolution.getValue())
        frame->d_resolution.setValue(screenSizes[resolution]);

    const BoundingBox bbox = GLContext::getGlContext()->getBBox();
    ImGui::SeparatorText("Bounding box");
    ImGui::TextDisabled("Min  %.3f  %.3f  %.3f",
                        bbox.minBBox()[0], bbox.minBBox()[1], bbox.minBBox()[2]);
    ImGui::TextDisabled("Max  %.3f  %.3f  %.3f",
                        bbox.maxBBox()[0], bbox.maxBBox()[1], bbox.maxBBox()[2]);

    bool recompute = general->d_recomputeBBoxEveryFrame.getValue();
    if (ImGui::Checkbox("Recompute every frame", &recompute))
        general->d_recomputeBBoxEveryFrame.setValue(recompute);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Refresh all visual-model bounds before each rendered frame.");
    ImGui::SameLine();
    if (ImGui::Button("Recompute now"))
        GLContext::getGlContext()->requestBBoxRecompute();
}

} // namespace

void RenderingMenu::draw_menu()
{
    auto* frame = getGLViewer()->getFrame();
    auto* flags = frame->getVisualFlags();

    // Built-in categories exist even in an otherwise empty scene. Plugin
    // flags appear automatically as soon as their renderer creates them.
    auto* general = flags->get<GeneralFlags>();
    flags->get<ModelDisplayFlags>();
    flags->get<LightFlags>();

    std::vector<RegisteredRenderingFlag> entries;
    RenderingCategoryRegistry::Controls categoryControls;
    const auto& allFlags = flags->internalData();
    for (auto item = allFlags.cbegin(); item != allFlags.cend(); ++item) {
        auto* flag = dynamic_cast<DisplayFlag*>(item->second.get());
        if (!flag) continue;
        RenderingCategoryRegistry::collect(
            item->second.get(), typeid(*flag), categoryControls);
        RenderingMenuEntry menu = RenderingMenuRegistry::entryFor(
            typeid(*flag), flag->getName());
        if (menu.tab.empty()) menu.tab = "Categories";
        entries.push_back({item->second.get(), flag, menu});
    }
    std::stable_sort(entries.begin(), entries.end(),
        [](const RegisteredRenderingFlag& a,
           const RegisteredRenderingFlag& b) {
            if (a.menu.order != b.menu.order) return a.menu.order < b.menu.order;
            return a.menu.section < b.menu.section;
        });

    auto drawTabEntries = [&](const char* tab) {
        for (const auto& entry : entries) {
            if (entry.menu.tab != tab) continue;
            bool open = true;
            if (!entry.menu.section.empty()) {
                ImGui::PushID(entry.data);
                open = beginBluePreviewSection(
                    "##DisplaySection", entry.menu.section.c_str(), true);
            }
            if (open) {
                GLMainMenuFactory::invoke(entry.data);
                if (dynamic_cast<LightFlags*>(entry.flag)) {
                    const auto& error = frame->shadowError();
                    if (!error.empty())
                        ImGui::TextWrapped("Shadow renderer: %s", error.c_str());
                }
                if (!entry.menu.section.empty()) ImGui::TreePop();
            }
            if (!entry.menu.section.empty()) ImGui::PopID();
        }
    };

    if (ImGui::BeginTabBar("RenderingFlagsTab")) {
        // First item is selected by default when the view is created.
        if (ImGui::BeginTabItem("Categories")) {
            drawCategories(categoryControls);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Display")) {
            if (beginBluePreviewSection("##SceneSection", "Scene", true)) {
                drawSceneSettings(frame, general);
                ImGui::TreePop();
            }
            drawTabEntries("Display");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}


void menu_general(gl::GeneralFlags *flag)
{
    auto row = [](const char* category, const char* label, Params<bool>& value) {
        ImGui::PushID(&value);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextDisabled("%s", category);
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(label);
        ImGui::TableSetColumnIndex(2);
        bool enabled = value.getValue();
        if (ImGui::Checkbox("##enabled", &enabled)) value.setValue(enabled);
        ImGui::PopID();
    };

    if (ImGui::BeginTable("##assist_display_flags", 3,
                          ImGuiTableFlags_RowBg |
                          ImGuiTableFlags_BordersInnerV |
                          ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Category", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Display flag", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Enabled", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableHeadersRow();
        row("Scene", "Axis", flag->d_show_axis);
        row("Scene", "Bounding box", flag->d_show_bbox);
        row("OpenGL", "Back-face culling", flag->d_GL_CULL_FACE);
        row("OpenGL", "Blending", flag->d_GL_BLEND);
        row("OpenGL", "Depth test", flag->d_GL_DEPTH_TEST);
        row("OpenGL", "Line smoothing", flag->d_GL_LINE_SMOOTH);
        row("OpenGL", "Multisampling", flag->d_GL_MULTISAMPLE);
        row("OpenGL", "Wireframe", flag->d_WIREFRAME);
        row("OpenGL", "Normalize normals", flag->d_GL_NORMALIZE);
        row("OpenGL", "Color material", flag->d_GL_COLOR_MATERIAL);
        ImGui::EndTable();
    }
}


void menu_ligh(gl::LightFlags *flag)
{
    bool cameraLight = flag->d_camera_light.getValue();
    if (ImGui::Checkbox("Camera light", &cameraLight))
        flag->d_camera_light.setValue(cameraLight);
    if (cameraLight) {
        float intensity = flag->d_camera_light_intensity.getValue();
        if (ImGui::SliderFloat("Camera light intensity", &intensity, 0.0f, 2.0f))
            flag->d_camera_light_intensity.setValue(intensity);
        ImGui::TextDisabled("Front lighting follows the view; scene lights stay in world space.");
        if (flag->d_scene_lights.getValue().activeCount() == N_LIGHT)
            ImGui::TextWrapped("All light slots are in use. Remove a scene light to enable camera lighting.");
    }
    ImGui::Separator();
    auto lmodel_ambient = flag->d_lmodel_ambient.getValue();
    if (ImGui::ColorEdit4(
            "Global ambient",
            lmodel_ambient.data(),
            ImGuiColorEditFlags_NoInputs)) {
        flag->d_lmodel_ambient.setValue(lmodel_ambient);
    }

    auto globalAmbientIntensity =
        flag->d_lmodel_ambient_intensity.getValue();

    if (ImGui::SliderFloat(
            "Global ambient intensity",
            &globalAmbientIntensity,
            0.0f,
            1.0f)) {
        flag->d_lmodel_ambient_intensity.setValue(
            globalAmbientIntensity);
    }

    auto two_side =
        flag->d_GL_LIGHT_MODEL_TWO_SIDE.getValue();

    if (ImGui::Checkbox(
            "GL_LIGHT_MODEL_TWO_SIDE",
            &two_side)) {
        flag->d_GL_LIGHT_MODEL_TWO_SIDE.setValue(two_side);
    }

    auto local_viewer =
        flag->d_GL_LIGHT_MODEL_LOCAL_VIEWER.getValue();

    if (ImGui::Checkbox(
            "GL_LIGHT_MODEL_LOCAL_VIEWER",
            &local_viewer)) {
        flag->d_GL_LIGHT_MODEL_LOCAL_VIEWER.setValue(local_viewer);
    }

    ImGui::TextDisabled(
        "OpenGL: w=0 directional, w=1 positional.");
    ImGui::TextDisabled(
        "Light coordinates are expressed in world space.");

    ImGui::Separator();
    const std::string lightsHeading = "Lights ("
        + std::to_string(flag->d_scene_lights.getValue().activeCount())
        + ")###AssistLightSection";
    if (ImGui::TreeNodeEx(lightsHeading.c_str(),
                          ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth)) {
        const bool full = flag->d_scene_lights.getValue().activeCount() >=
                          unsigned(N_LIGHT - (cameraLight ? 1 : 0));
        ImGui::BeginDisabled(full);
        if (ImGui::Button("Add positional light")) {
            auto &lights = flag->d_scene_lights.beginEdit();
            lights.add_light(GLContext::getGlContext()->getBBox());
            flag->d_scene_lights.endEdit();
        }

        ImGui::EndDisabled();

        for (unsigned i = 0; i < N_LIGHT; ++i) {

            const auto &light =
                flag->d_scene_lights.getValue().getLights(i);

            if (!light.use)
                continue;

            ImGui::PushID(static_cast<int>(i));

            const char* title = std::abs(light.lightPosition[3]) < 0.5f
                ? "Directional light" : "Positional light";

            const bool open =
                ImGui::TreeNodeEx(
                    title,
                    ImGuiTreeNodeFlags_DefaultOpen);

            ImGui::SameLine();

            if (ImGui::SmallButton("Remove")) {
                editLight(flag, i, [](auto &l) {
                    l.use = false;
                });

                if (open)
                    ImGui::TreePop();

                ImGui::PopID();
                continue;
            }

            if (open) {

                auto p = light.lightPosition;
                auto ambient = light.ambientLight;
                float ambientIntensity = light.ambientIntensity;
                auto diffuse = light.diffuseLight;
                auto specular = light.specular;
                float attenuation = light.attenuation;
                bool draw = light.draw;

                /*
                 * OpenGL homogeneous light convention:
                 *
                 *   w = 0 -> directional
                 *   w = 1 -> positional
                 */
                bool directional =
                    std::abs(p[3]) < 0.5f;

                if (ImGui::Checkbox("Directional", &directional)) {
                    editLight(flag, i, [directional](auto &l) {
                        if (directional) {
                            l.lightPosition[3] = 0.0f;
                            normalizeDirection(l.lightPosition);
                        }
                        else {
                            l.lightPosition[3] = 1.0f;
                        }
                    });
                }

                if (ImGui::Checkbox("Draw debug light", &draw)) {
                    editLight(flag, i, [draw](auto &l) {
                        l.draw = draw;
                    });
                }

                bool castsShadow = flag->castsShadow(i);
                if (ImGui::Checkbox("Cast shadows", &castsShadow))
                    flag->setCastsShadow(i, castsShadow);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Cast shadows with this scene light. Only the first N selected enabled lights are rendered.");

                // attachment to a pose or a point of the scene (Lilian, 19/11/2026)
                const bool attached = !light.attach.empty();
                if (ImGui::BeginCombo("Attach to", attached ? light.attach.c_str() : "None (fixed)")) {
                    if (ImGui::Selectable("None (fixed)", !attached))
                        editLight(flag, i, [](auto &l) { l.attach.clear(); });
                    for (const auto &name : LightAttachment::candidates()) {
                        if (ImGui::Selectable(name.c_str(), name == light.attach))
                            editLight(flag, i, [&name](auto &l) {
                                l.attach = name;
                                l.lightPosition[3] = 1.0f;   // positional
                            });
                    }
                    ImGui::EndCombo();
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Pose (Rigid3d) or point (Vec3d) of the scene the light follows; saved in the view file.");

                if (attached) {
                    const char *axes[] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};
                    int axis = static_cast<int>(std::min(light.attachAxis, 5u));
                    if (ImGui::Combo("Shines along", &axis, axes, 6))
                        editLight(flag, i, [axis](auto &l) { l.attachAxis = static_cast<unsigned>(axis); });
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("Axis of the attached pose along which the light shines (a point has no orientation: world axis).");
                    const auto &e = flag->effectivePosition(i);
                    ImGui::TextDisabled("Current position: %.1f %.1f %.1f", e[0], e[1], e[2]);
                }

                float xyz[3] = {
                    p[0],
                    p[1],
                    p[2]
                };

                if (attached) {
                    // position given by the attached pose
                } else if (directional) {
                    if (ImGui::InputFloat3("Direction", xyz)) {
                        editLight(flag, i, [&](auto &l) {
                            l.lightPosition[0] = xyz[0];
                            l.lightPosition[1] = xyz[1];
                            l.lightPosition[2] = xyz[2];
                            l.lightPosition[3] = 0.0f;
                            normalizeDirection(l.lightPosition);
                        });
                    }

                    if (ImGui::Button("+X")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = Vec4f(1, 0, 0, 0);
                        });
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("-X")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = Vec4f(-1, 0, 0, 0);
                        });
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("+Y")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = Vec4f(0, 1, 0, 0);
                        });
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("-Y")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = Vec4f(0, -1, 0, 0);
                        });
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("+Z")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = Vec4f(0, 0, 1, 0);
                        });
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("-Z")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = Vec4f(0, 0, -1, 0);
                        });
                    }
                }
                else {
                    if (ImGui::InputFloat3("World position", xyz)) {
                        editLight(flag, i, [&](auto &l) {
                            l.lightPosition[0] = xyz[0];
                            l.lightPosition[1] = xyz[1];
                            l.lightPosition[2] = xyz[2];
                            l.lightPosition[3] = 1.0f;
                        });
                    }

                    if (ImGui::Button("Place above scene")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = LightFlags::SceneLights::scenePosition(GLContext::getGlContext()->getBBox());
                        });
                    }
                    ImGui::TextDisabled("Emits in all directions. No attenuation by default.");
                    if (ImGui::Button("World origin")) {
                        editLight(flag, i, [](auto &l) {
                            l.lightPosition = Vec4f(0, 0, 0, 1);
                        });
                    }
                }

                if (ImGui::ColorEdit4(
                        "Ambient",
                        ambient.data(),
                        ImGuiColorEditFlags_NoInputs)) {
                    editLight(flag, i, [&](auto &l) {
                        l.ambientLight = ambient;
                    });
                }

                if (ImGui::SliderFloat(
                        "Ambient intensity",
                        &ambientIntensity,
                        0.0f,
                        1.0f)) {
                    editLight(flag, i, [&](auto &l) {
                        l.ambientIntensity = ambientIntensity;
                    });
                }

                if (ImGui::ColorEdit4(
                        "Diffuse",
                        diffuse.data(),
                        ImGuiColorEditFlags_NoInputs)) {
                    editLight(flag, i, [&](auto &l) {
                        l.diffuseLight = diffuse;
                    });
                }

                if (ImGui::ColorEdit4(
                        "Specular",
                        specular.data(),
                        ImGuiColorEditFlags_NoInputs)) {
                    editLight(flag, i, [&](auto &l) {
                        l.specular = specular;
                    });
                }

                if (!directional || attached) {
                    if (ImGui::InputFloat(
                            "Linear attenuation",
                            &attenuation)) {

                        attenuation =
                            std::max(0.0f, attenuation);

                        editLight(flag, i, [&](auto &l) {
                            l.attenuation = attenuation;
                        });
                    }
                    float quadratic = light.quadraticAttenuation;
                    if (ImGui::InputFloat("Quadratic attenuation", &quadratic, 0.0f, 0.0f, "%.6f"))
                        editLight(flag, i, [quadratic](auto &l) { l.quadraticAttenuation = std::max(0.0f, quadratic); });
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("Intensity / (1 + linear d + quadratic d^2), d in scene units (mm).");
                }
                if (attached) {
                    bool spot = light.spotCutoff < 90.0f;
                    if (ImGui::Checkbox("Spot", &spot))
                        editLight(flag, i, [spot](auto &l) { l.spotCutoff = spot ? 45.0f : 180.0f; });
                    if (spot) {
                        float cutoff = light.spotCutoff;
                        if (ImGui::SliderFloat("Cone half angle", &cutoff, 1.0f, 89.0f, "%.0f deg"))
                            editLight(flag, i, [cutoff](auto &l) { l.spotCutoff = cutoff; });
                        float exponent = light.spotExponent;
                        if (ImGui::SliderFloat("Concentration", &exponent, 0.0f, 128.0f, "%.0f"))
                            editLight(flag, i, [exponent](auto &l) { l.spotExponent = exponent; });
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("0: uniform in the cone; higher: brighter on its axis, softer edge.");
                    }
                }
                else {
                    ImGui::TextDisabled(
                        "Attenuation is ignored for directional lights.");
                }

                ImGui::TreePop();
            }

            ImGui::PopID();
        }

        ImGui::TreePop();
    }

    ImGui::Separator();
    const std::string shadowsHeading = std::string("Shadows (")
        + (flag->d_shadows_enabled.getValue() ? "On" : "Off")
        + ")###AssistShadowSection";
    if (ImGui::TreeNodeEx(shadowsHeading.c_str(),
                          ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth)) {
        bool enabled = flag->d_shadows_enabled.getValue();
        if (ImGui::Checkbox("Enable shadows", &enabled))
            flag->d_shadows_enabled.setValue(enabled);

        ImGui::TextDisabled("Directional lights use one depth pass.");
        ImGui::TextDisabled("Positional lights use six depth passes.");
        ImGui::TextDisabled("Settings are stored per OpenGL view.");

        ImGui::BeginDisabled(!enabled);
        const int resolutions[] = {512, 1024, 2048, 4096};
        const char* resolutionLabels[] = {
            "Fast (512)", "Balanced (1024)", "High (2048)", "Ultra (4096)"
        };
        int resolutionChoice = 1;
        for (int i = 0; i < 4; ++i)
            if (flag->d_shadow_resolution.getValue() == resolutions[i])
                resolutionChoice = i;
        if (ImGui::Combo("Shadow quality", &resolutionChoice,
                         resolutionLabels, 4))
            flag->d_shadow_resolution.setValue(resolutions[resolutionChoice]);

        int maxLights = std::clamp(flag->d_shadow_max_lights.getValue(), 1, N_LIGHT);
        if (ImGui::SliderInt("Shadow-casting lights", &maxLights, 1, N_LIGHT))
            flag->d_shadow_max_lights.setValue(maxLights);

        float strength = flag->d_shadow_strength.getValue();
        if (ImGui::SliderFloat("Shadow intensity", &strength, 0.0f, 1.0f))
            flag->d_shadow_strength.setValue(strength);

        float softness = flag->d_shadow_filter_radius.getValue();
        if (ImGui::SliderFloat("Shadow softness", &softness, 0.0f, 4.0f))
            flag->d_shadow_filter_radius.setValue(softness);

        float bias = flag->d_shadow_bias.getValue();
        if (ImGui::SliderFloat("Shadow depth bias", &bias, 0.0001f, 0.02f,
                               "%.4f"))
            flag->d_shadow_bias.setValue(bias);

        ImGui::EndDisabled();
        ImGui::TextDisabled("Camera-following light does not cast shadows.");
        ImGui::Text("Selected scene lights: %zu", flag->activeShadowLights().size());
        ImGui::TreePop();
    }
}


static void initPlugin();
static const bool initPluginAtLoad = []() {
    initPlugin();
    return true;
}();

static void initPlugin(void)
{
    RenderingCategoryRegistry::add<gl::ModelDisplayFlags>(
        &collectModelCategories);
    RenderingCategoryRegistry::add<gl::GeneralFlags>(
        &collectGeneralCategories);
    RenderingMenuRegistry::add<gl::GeneralFlags>(
        "Display", "General", 0, &menu_general);
    RenderingMenuRegistry::add<gl::LightFlags>(
        "Display", "Lighting", 1, &menu_ligh);
    // Rendering is the default OpenGL-side panel. Selection can still request
    // focus explicitly after a pick, but a newly opened view starts on the
    // scene display controls rather than an empty inspector.
    GLMenu::addMenu<RenderingMenu>(0);
}

} // namespace assist::gl
