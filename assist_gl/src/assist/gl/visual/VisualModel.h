#pragma once

#include <assist/core/model/nodes/DataNode.h>
#include <assist/gl/visual/VisualFlags.h>
#include <assist/gl/type/BoundingBox.h>
#include <utility>
#include <vector>

namespace assist::gl {

class BaseVisualModel : public assist::core::InternalData {
    friend struct OpenglFactoryTag;
    friend class GLContext;

public:
    typedef std::shared_ptr<BaseVisualModel> SPtr;
    typedef std::weak_ptr<BaseVisualModel> WPtr;

    Params<bool> d_show;
    Params<std::string> d_category;

    bool isSelected() const { return m_selected; }
    void setSelected(bool selected) { m_selected = selected; }

private:
    bool m_selected = false;
    std::vector<VisualCategory> m_displayCategories;
    std::vector<VisualCategory> m_requiredDisplayCategories;

public:
    BaseVisualModel()
        : d_show(_init(true, "show", "Show the object"))
        , d_category(_init(std::string{}, "category",
                           "OpenGL visibility category (empty = uncategorized)"))
    {
        d_show.add_callback([this]() {
            for (auto *c : getChilds())
                c->d_show.setValue(d_show.getValue());
        });
    }

    virtual Iterable<BaseVisualModel> getChilds() = 0;

    virtual bool hasChild() { return !getChilds().empty(); }

    // Plugins may call this in their visual-model constructors.
    // Duplicate names create only one checkbox, even across plugins.
    void registerDisplayCategory(std::string name, bool enabledByDefault = true) {
        if (name.empty()) return;
        for (auto& category : m_displayCategories) {
            if (category.name == name) {
                category.enabledByDefault =
                    category.enabledByDefault && enabledByDefault;
                return;
            }
        }
        m_displayCategories.push_back(VisualCategory{std::move(name), enabledByDefault});
    }

    // A renderer may draw several independent overlays. Register each menu
    // control without requiring all of them to be enabled at once.
    void addDisplayCategory(std::string name, bool enabledByDefault = true) {
        if (name.empty()) return;
        registerDisplayCategory(name, enabledByDefault);
        for (const auto& category : m_requiredDisplayCategories)
            if (category.name == name) return;
        m_requiredDisplayCategories.push_back(VisualCategory{std::move(name), enabledByDefault});
    }

    const std::vector<VisualCategory>& displayCategories() const {
        return m_displayCategories;
    }

    // The editable category string can also be supplied by a derived visual.
    // Legacy addDisplayCategory() registrations remain independently supported.
    virtual std::string getDisplayCategory() const {
        return d_category.getValue();
    }

    bool isDrawEnabled(VisualFlags* flags) const {
        if (!d_show.getValue()) return false;
        auto* categories = flags->get<ModelDisplayFlags>();
        if (!categories->permits(m_requiredDisplayCategories)) return false;
        const std::string name = getDisplayCategory();
        if (!name.empty())
            return categories->isEnabled(VisualCategory{name, true});
        // Ordinary ASSIST visual models share one explicit, user-visible
        // default category. Models that declare plugin categories keep their
        // existing requirements and are not forced into Visual as well.
        return !displayCategories().empty() || categories->isEnabled(
            VisualCategory{ModelDisplayFlags::DEFAULT_VISUAL_CATEGORY, true});
    }

    // Override to true for purely structural nodes that never render anything.
    virtual bool isEmpty() const { return false; }

    virtual const char *getName() const = 0;
    virtual std::string getGlClassName() const = 0;

    BaseVisualModel *getChild(const std::string &classname,
                              const std::string &name)
    {
        for (auto child : getChilds()) {
            if (child->getClassName() == classname &&
                name == child->getName()) {
                return child;
            }
        }
        return NULL;
    }

    virtual void computeBBox(assist::gl::BoundingBox &) {}
    virtual void preDraw(VisualFlags * /*cam*/) {}
    virtual void draw(VisualFlags * /*cam*/) {}
    virtual void drawTransparent(VisualFlags * /*cam*/) {}
    virtual void postDraw(VisualFlags * /*cam*/) {}
    virtual void init(VisualFlags * /*cam*/) {}

    /*
     * Return the complete bounding box of this visual model, including all
     * its visual children. This is what camera framing should use.
     */
    BoundingBox getBoundingBox()
    {
        BoundingBox bbox;
        do_computeBBox(bbox);
        return bbox;
    }

protected:

    /*
     * Normal rendering / picking pass.
     *
     * 0      : background
     * 1..255 : model IDs
     *
     * The stencil follows the normal depth visibility:
     * a fragment that fails the depth test MUST NOT steal the picking ID.
     */
    GLuint prepareSelection(VisualFlags *flags)
    {
        if (!flags->pickModels)
            return 0;

        GLuint id = 0;

        // Reuse the same ID in opaque/transparent passes.
        for (size_t i = 0; i < flags->pickModels->size(); ++i) {
            if ((*flags->pickModels)[i] == this) {
                id = static_cast<GLuint>(i + 1);
                break;
            }
        }

        if (id == 0) {
            if (flags->pickModels->size() >= 255) {
                glStencilMask(0x00);
                return 0;
            }

            flags->pickModels->push_back(this);
            id = static_cast<GLuint>(flags->pickModels->size());
        }

        glEnable(GL_STENCIL_TEST);
        glStencilMask(0xff);
        glStencilFunc(GL_ALWAYS, static_cast<GLint>(id), 0xff);

        // Correct behavior for PICKING:
        // hidden fragments keep the ID of the visible object.
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

        return id;
    }

    /*
     * Outline pass.
     *
     * All selected objects write the same stencil value (1).
     * Depth is deliberately ignored: we want the complete 2D projection of
     * the selected object, without holes caused by objects in front of it.
     */
    void prepareSelectionMask()
    {
        glEnable(GL_STENCIL_TEST);
        glStencilMask(0xff);
        glStencilFunc(GL_ALWAYS, 1, 0xff);

        // Replace even if a renderer happens to re-enable the depth test.
        glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);

        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);

        // The outline pass must never modify the rendered image.
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    }

    void do_computeBBox(BoundingBox &m_bbox)
    {
        computeBBox(m_bbox);
        for (auto c : getChilds())
            c->do_computeBBox(m_bbox);
    }

    void do_preDraw(VisualFlags *cam)
    {
        if (isDrawEnabled(cam)) {
            if (cam->selectionMaskPass) {
                /*
                 * preDraw/fwdDraw may be required for renderer state
                 * (SOFA shaders, transforms, etc.), but it must not write the
                 * selection stencil by itself.
                 */
                glPushAttrib(
                    GL_STENCIL_BUFFER_BIT |
                    GL_DEPTH_BUFFER_BIT |
                    GL_COLOR_BUFFER_BIT |
                    GL_ENABLE_BIT);

                glStencilMask(0x00);
                glDepthMask(GL_FALSE);
                glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

                preDraw(cam);

                glPopAttrib();
            } else {
                preDraw(cam);
            }
        }

        for (auto c : getChilds())
            c->do_preDraw(cam);
    }

    void do_draw(VisualFlags *cam)
    {
        if (isDrawEnabled(cam) && !isEmpty()) {

            // In the mask pass, unselected models do not render at all.
            if (!cam->selectionMaskPass || isSelected()) {
                glPushAttrib(
                    GL_STENCIL_BUFFER_BIT |
                    GL_DEPTH_BUFFER_BIT |
                    GL_COLOR_BUFFER_BIT |
                    GL_ENABLE_BIT);

                if (cam->selectionMaskPass)
                    prepareSelectionMask();
                else
                    prepareSelection(cam);

                draw(cam);

                glPopAttrib();
            }
        }

        for (auto c : getChilds())
            c->do_draw(cam);
    }

    void do_drawTransparent(VisualFlags *cam)
    {
        if (isDrawEnabled(cam) && !isEmpty()) {

            // Same policy as the opaque pass.
            if (!cam->selectionMaskPass || isSelected()) {
                glPushAttrib(
                    GL_STENCIL_BUFFER_BIT |
                    GL_DEPTH_BUFFER_BIT |
                    GL_COLOR_BUFFER_BIT |
                    GL_ENABLE_BIT);

                if (cam->selectionMaskPass)
                    prepareSelectionMask();
                else
                    prepareSelection(cam);

                drawTransparent(cam);

                glPopAttrib();
            }
        }

        for (auto c : getChilds())
            c->do_drawTransparent(cam);
    }

    void do_postDraw(VisualFlags *cam)
    {
        /*
         * postDraw is never allowed to contribute to picking or to the
         * selection silhouette. Helpers, overlays, grids, debug drawings,
         * bwdDraw(), etc. are outside both masks.
         */
        if (isDrawEnabled(cam)) {
            glPushAttrib(
                GL_STENCIL_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT |
                GL_COLOR_BUFFER_BIT |
                GL_ENABLE_BIT);

            glStencilMask(0x00);

            if (cam->selectionMaskPass) {
                glDepthMask(GL_FALSE);
                glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            }

            postDraw(cam);

            glPopAttrib();
        }

        for (auto c : getChilds())
            c->do_postDraw(cam);
    }

    void do_init(VisualFlags *cam)
    {
        init(cam);

        for (auto c : getChilds())
            c->do_init(cam);
    }
};


class OwnerVisualModel : public BaseVisualModel {
public:
    virtual core::InternalDataOwner *getOwner() = 0;
    Iterable<BaseVisualModel> getChilds() override;
};


template<class OBJECT>
class VisualModel : public OwnerVisualModel {
public:
    typedef OBJECT INTERNAL_OBJECT;

    VisualModel(OBJECT *obj)
        : m_object(obj)
    {}

    inline const OBJECT *getThis() const { return m_object; }

    inline OBJECT *getThis() { return m_object; }

    const char *getName() const override
    {
        return m_object->getName();
    }

    core::InternalDataOwner *getOwner() override
    {
        return m_object;
    }

    std::string getClassName() const override
    {
        return core::helper::NameDecoder::decodeClassName(typeid(OBJECT));
    }

    std::string getGlClassName() const override
    {
        return core::helper::NameDecoder::decodeClassName(typeid(*this));
    }

protected:
    OBJECT *m_object;
};

}
