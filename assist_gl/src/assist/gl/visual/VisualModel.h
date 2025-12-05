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

private:
    std::map<std::string,bool> m_flags;
};

class BaseVisualModel : public assist::core::InternalData {
    friend class VisulFactory;
public:

    typedef std::shared_ptr<BaseVisualModel> SPtr;
    typedef std::weak_ptr<BaseVisualModel> WPtr;

    Params<bool> d_show;

    BaseVisualModel()
    : d_show(initParams(&d_show, true, "show","Show the object"))
    {}

    virtual const std::string getClassName() const = 0;

    virtual const std::string getFullName() = 0;

    const std::string getName() { return getFullName(); }

    void computeBBox() {
        m_bbox.clear();
        computeBBox(m_bbox);
    }

    virtual void computeBBox(assist::gl::BoundingBox &) {}

    virtual void preDraw(const DisplayFlag * /*cam*/) {}

    virtual void draw(const DisplayFlag * /*c*/) {}

    virtual void drawTransparent(const DisplayFlag * /*cam*/) {}

    virtual void postDraw(const DisplayFlag * /*cam*/) {}

    virtual void init() {}

    const BoundingBox & getBBox() { return m_bbox; }

    virtual core::InternalDataOwner * getOwner() = 0;

protected:
    BoundingBox m_bbox;
};

template<class OBJECT>
class VisualModel : public BaseVisualModel {
    friend class VisualFactory;
public:

    typedef OBJECT INTERNAL_OBJECT;

    VisualModel(OBJECT * obj)
    : m_object(obj) {}

    inline OBJECT * getThis() {  return m_object; }

    const std::string getFullName() override { return getClassName() + ":" + getObjectName(); }

    const std::string getClassName() const override {
        if (m_object==NULL) return std::string("Invalid");
        return m_object->getClassName();
    }

    const std::string getObjectName() {
        if (m_object==NULL) return std::string("Invalid");
        return m_object->getName();
    }

    core::InternalDataOwner * getOwner() override { return m_object; }

private:
    OBJECT * m_object;
};


}

