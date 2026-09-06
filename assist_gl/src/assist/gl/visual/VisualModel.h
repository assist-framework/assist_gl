#pragma once

#include <assist/core/model/nodes/DataNode.h>
#include <assist/gl/visual/VisualFlags.h>
#include <assist/gl/type/BoundingBox.h>

namespace assist::gl {

class BaseVisualModel : public assist::core::InternalData {
    friend struct OpenglFactoryTag;
    friend class GLContext;

public:
    typedef std::shared_ptr<BaseVisualModel> SPtr;
    typedef std::weak_ptr<BaseVisualModel> WPtr;

    Params<bool> d_show;

    bool isSelected() const { return m_selected; }
    void setSelected(bool selected) { m_selected = selected; }

private:
    bool m_selected = false;

public:
    BaseVisualModel()
        : d_show(_init(true, "show", "Show the object"))
    {
        d_show.add_callback([this]() {
            for (auto *c : getChilds())
                c->d_show.setValue(d_show.getValue());
        });
    }

    virtual Iterable<BaseVisualModel> getChilds() = 0;

    virtual bool hasChild() { return !getChilds().empty(); }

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

protected:
    /*
     * Assign an independent stencil ID to THIS BaseVisualModel.
     *
     * 0      : background
     * 1..255 : model IDs
     *
     * There is deliberately no parentSelected logic. Every child returned
     * by getChilds() is treated as a different selectable object.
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

        // Picking must follow normal depth visibility.
        // IMPORTANT: keep on depth failure. GL_REPLACE on depth failure would
        // allow a hidden object drawn later to steal the picking ID.
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

        return id;
    }

    void captureSelectionIfNeeded(VisualFlags *flags, GLuint id)
    {
        if (id != 0 && isSelected() && flags->captureSelectedMask)
            flags->captureSelectedMask(id);
    }

    void do_computeBBox(BoundingBox &m_bbox)
    {
        computeBBox(m_bbox);
        for (auto c : getChilds())
            c->do_computeBBox(m_bbox);
    }

    void do_preDraw(VisualFlags *cam)
    {
        if (d_show.getValue())
            preDraw(cam);

        for (auto c : getChilds())
            c->do_preDraw(cam);
    }

    void do_draw(VisualFlags *cam)
    {
        if (d_show.getValue() && !isEmpty()) {
            glPushAttrib(
                GL_STENCIL_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT |
                GL_COLOR_BUFFER_BIT |
                GL_ENABLE_BIT);

            const GLuint id = prepareSelection(cam);
            draw(cam);

            // Snapshot the selected object's mask NOW, before any object drawn
            // afterwards can overwrite its stencil pixels and create false
            // internal contours.
            captureSelectionIfNeeded(cam, id);

            glPopAttrib();
        }

        for (auto c : getChilds())
            c->do_draw(cam);
    }

    void do_drawTransparent(VisualFlags *cam)
    {
        if (d_show.getValue() && !isEmpty()) {
            glPushAttrib(
                GL_STENCIL_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT |
                GL_COLOR_BUFFER_BIT |
                GL_ENABLE_BIT);

            const GLuint id = prepareSelection(cam);
            drawTransparent(cam);

            // OR-ed into the same selection mask by GLRenderingFrame.
            captureSelectionIfNeeded(cam, id);

            glPopAttrib();
        }

        for (auto c : getChilds())
            c->do_drawTransparent(cam);
    }

    void do_postDraw(VisualFlags *cam)
    {
        /*
         * postDraw is intentionally NOT part of the ID/stencil picking pass.
         * Helpers, overlays, grids, debug drawings, etc. must not inherit or
         * overwrite a model's picking ID.
         */
        if (d_show.getValue())
            postDraw(cam);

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
