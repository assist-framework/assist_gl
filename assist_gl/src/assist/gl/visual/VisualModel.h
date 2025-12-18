#pragma once

#include <assist/core/model/nodes/DataNode.h>
#include <assist/gl/visual/VisualFlags.h>
#include <assist/gl/type/BoundingBox.h>

namespace assist::gl {

class BaseVisualModel : public virtual assist::core::InternalData {
    friend class VisulFactory;
    friend class GLContext;
public:

    typedef std::shared_ptr<BaseVisualModel> SPtr;
    typedef std::weak_ptr<BaseVisualModel> WPtr;

    Params<bool> d_show;

    BaseVisualModel(BaseVisualModel * parent)
    : d_show(initParams(&d_show, true, "show","Show the object"))
    , m_parent(parent)
    {
        if (m_parent) {
            m_parent->m_childs.insert(this);
        }

        d_show.add_callback([this](){
            for(auto * c : m_childs)
                c->d_show.setValue(d_show.getValue());
        });
    }

    virtual ~BaseVisualModel() {
        if (m_parent) {
            m_parent->m_childs.erase(this);
        }
    }

protected:
    virtual void update_child_models() {}

    virtual void computeBBox(assist::gl::BoundingBox &) {}

    virtual void preDraw(VisualFlags * /*cam*/) {}

    virtual void draw(VisualFlags * /*c*/) {}

    virtual void drawTransparent(VisualFlags * /*cam*/) {}

    virtual void postDraw(VisualFlags * /*cam*/) {}

    virtual void init() {}

public:
    const BoundingBox & getBBox() { return m_bbox; }

    virtual const char * getName() const = 0;

    virtual std::string getGlClassName() const = 0;

    virtual const std::set<BaseVisualModel*> & getChilds() { return m_childs; }

    BaseVisualModel * getChild(const std::string & classname,const std::string & name) {
        for (BaseVisualModel* child : getChilds()) {
           if (child->getClassName() == classname && name == child->getName())            {
               return child;
           }
        }
        return NULL;
    }

protected:
    BoundingBox m_bbox;
    std::set<BaseVisualModel*> m_childs;
    BaseVisualModel * m_parent;

protected:
    void do_computeBBox() {
        m_bbox.clear();
        computeBBox(m_bbox);
        for (auto it=m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_computeBBox();
            m_bbox.include((*it)->m_bbox);
        }
    }

    void do_preDraw(VisualFlags * cam) {
        if (d_show.getValue()) preDraw(cam);
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_preDraw(cam);
        }
    }

    void do_draw(VisualFlags * cam) {
        if (d_show.getValue()) draw(cam);
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_preDraw(cam);
        }
    }

    void do_drawTransparent(VisualFlags * cam) {
        if (d_show.getValue()) drawTransparent(cam);
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_drawTransparent(cam);
        }
    }

    void do_postDraw(VisualFlags * cam) {
        if (d_show.getValue()) postDraw(cam);
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_postDraw(cam);
        }
    }

    void do_init() {
        init();
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_init();
        }
    }

    void do_update_child_models() {
        update_child_models();
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_update_child_models();
        }
    }
};

class BaseVisualModelOwner : public BaseVisualModel {
public:

    BaseVisualModelOwner(BaseVisualModel * parent)
    : BaseVisualModel(parent) {}

    virtual core::InternalDataOwner * getOwner() = 0;

};


}

