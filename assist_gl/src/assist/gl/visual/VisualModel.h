#pragma once

#include <assist/core/model/nodes/DataNode.h>
//#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/type/BoundingBox.h>
// #include <assist/xml/XmlLoader.h>

namespace assist::gl {

//class BaseCamera;
class DisplayFlag {
public:

    friend inline std::istream& operator>>(std::istream& in,  DisplayFlag & map) {
        std::string tempVal;

        map.m_flags.clear();
        while(std::getline(in, tempVal, ' '))
        {
            map.m_flags[tempVal] = true;
        }
        return in;
    }

    friend inline std::ostream& operator<<(std::ostream& out, const DisplayFlag& map) {
        for(auto & item : map.m_flags)
            if(item.second)
                out<<item.first<<" ";
        return out;
    }


    bool getFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        if (it==m_flags.cend()) return false;
        return it->second;
    }

    void setFlag(const std::string & str,bool v) {
        m_flags[str] = v;
    }

    bool hasFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        return it!=m_flags.cend();
    }

    template<class T>
    void set(T * flag) const {
        m_type_flags[&typeid(T)] = flag;
    }

    template<class T>
    const T * get() const {
        auto it = m_type_flags.find(&typeid(T));
        if (it == m_type_flags.cend()) return NULL;
        return it->second;
    }

private:
    std::map<std::string,bool> m_flags;
    mutable std::map<const std::type_info *, void *> m_type_flags;
};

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
    }

    virtual ~BaseVisualModel() {
        if (m_parent) {
            m_parent->m_childs.erase(this);
        }
    }

    bool isVisible() {
        if (m_parent==NULL) return d_show.getValue();
        else return d_show.getValue() && m_parent->isVisible();
    }

protected:
    virtual void update_child_models() {}

    virtual void computeBBox(assist::gl::BoundingBox &) {}

    virtual void preDraw(const DisplayFlag * /*cam*/) {}

    virtual void draw(const DisplayFlag * /*c*/) {}

    virtual void drawTransparent(const DisplayFlag * /*cam*/) {}

    virtual void postDraw(const DisplayFlag * /*cam*/) {}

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

    void do_preDraw(const DisplayFlag * cam) {
        preDraw(cam);
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_preDraw(cam);
        }
    }

    void do_draw(const DisplayFlag * cam) {
        draw(cam);
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_preDraw(cam);
        }
    }

    void do_drawTransparent(const DisplayFlag * cam) {
        drawTransparent(cam);
        for (auto it = m_childs.cbegin();it!=m_childs.cend();it++) {
            (*it)->do_drawTransparent(cam);
        }
    }

    void do_postDraw(const DisplayFlag * cam) {
        postDraw(cam);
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

