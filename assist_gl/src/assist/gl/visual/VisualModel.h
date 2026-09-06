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
    : d_show(_init(true, "show","Show the object"))
    {
        d_show.add_callback([this](){
            for(auto * c : getChilds())
                c->d_show.setValue(d_show.getValue());
        });
    }

    virtual Iterable<BaseVisualModel> getChilds() = 0;

    // Structural children, including models without their own rendering.
    virtual bool hasChild() { return !getChilds().empty(); }

    // Whether this model has no rendering of its own (independent of children).
    virtual bool isEmpty() const { return false; }

    virtual const char * getName() const = 0;

    virtual std::string getGlClassName() const = 0;

    BaseVisualModel * getChild(const std::string & classname,const std::string & name) {
        for (auto child : getChilds()) {
           if (child->getClassName() == classname && name == child->getName())            {
               return child;
           }
        }
        return NULL;
    }

    virtual void computeBBox(assist::gl::BoundingBox &) {}

    virtual void preDraw(VisualFlags * /*cam*/) {}

    virtual void draw(VisualFlags * /*c*/) {}

    virtual void drawTransparent(VisualFlags * /*cam*/) {}

    virtual void postDraw(VisualFlags * /*cam*/) {}

    virtual void init(VisualFlags * /*cam*/) {}

protected:
    void prepareSelection(VisualFlags * flags, bool parentSelected) {
        if (flags->selectionOutline) {
            glEnable(GL_STENCIL_TEST);
            glStencilMask(0xff);
            glStencilFunc(GL_ALWAYS, (parentSelected || isSelected()) ? 1 : 0, 0xff);
            glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        }
        if (flags->pickModels) {
            flags->pickModels->push_back(this);
            glLoadName(static_cast<GLuint>(flags->pickModels->size()));
        }
    }

    void do_computeBBox(BoundingBox & m_bbox) {
        computeBBox(m_bbox);
        for (auto c : getChilds()) {
            c->do_computeBBox(m_bbox);
        }
    }

    void do_preDraw(VisualFlags * cam) {
        if (d_show.getValue()) preDraw(cam);

        for (auto c : getChilds()) {
            c->do_preDraw(cam);
        }
    }

    void do_draw(VisualFlags * cam, bool parentSelected = false) {
        prepareSelection(cam, parentSelected);
        if (d_show.getValue()) draw(cam);
        for (auto c : getChilds()) {
            c->do_draw(cam, parentSelected || isSelected());
        }
    }

    void do_drawTransparent(VisualFlags * cam, bool parentSelected = false) {
        prepareSelection(cam, parentSelected);
        if (d_show.getValue()) drawTransparent(cam);
        for (auto c : getChilds()) {
            c->do_drawTransparent(cam, parentSelected || isSelected());
        }
    }

    void do_postDraw(VisualFlags * cam) {
        if (d_show.getValue()) postDraw(cam);
        for (auto c : getChilds()) {
            c->do_postDraw(cam);
        }
    }

    void do_init(VisualFlags * cam) {
        init(cam);
        for (auto c : getChilds()) {
            c->do_init(cam);
        }
    }
};


class OwnerVisualModel : public BaseVisualModel {
public:

    virtual core::InternalDataOwner * getOwner() = 0;

    Iterable<BaseVisualModel> getChilds() override;

};

template<class OBJECT>
class VisualModel : public OwnerVisualModel {
public:

    typedef OBJECT INTERNAL_OBJECT;

    VisualModel(OBJECT * obj)
    : m_object(obj) {}

    inline OBJECT * getThis() {  return m_object; }

    const char * getName() const override { return m_object->getName(); }

    core::InternalDataOwner * getOwner() override { return m_object; }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(OBJECT)); }

    std::string getGlClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

protected:
    OBJECT * m_object;
};


}

