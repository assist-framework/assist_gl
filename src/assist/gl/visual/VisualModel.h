#pragma once

#include <assist/core/model/DataNode.h>
//#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/type/BoundingBox.h>

namespace assist::gl {

class BaseCamera;

class BaseVisualModel : public assist::core::InternalDataContainer::InternalDataWithParams {
    friend class VisulFactory;
public:

    Params<bool> d_show;

    BaseVisualModel()
    : d_show(initParams(&d_show, true, "show","Show the object"))
    {}

    virtual void computeBBox(assist::gl::BoundingBox &) = 0;

    virtual void draw(BaseCamera * c) = 0;

//	virtual void setName(std::string name) { m_name = name;}

    virtual core::BaseNode::WPtr getNode() = 0;

    virtual const std::string getClassName() = 0;

    virtual const std::string getFullName() = 0;

    virtual void init() {}
};

template<class OBJECT>
class VisualModel : public BaseVisualModel {
    friend class VisualFactory;
public:

    VisualModel()
    : m_node(core::BaseNode::WPtr())
    , m_object(NULL) {}

    virtual void draw(BaseCamera * c) { draw(getThis(),c); }

    virtual void draw(OBJECT * ,BaseCamera * ) {}

    void computeBBox(assist::gl::BoundingBox & bbox) { computeBBox(getThis(),bbox); }

    virtual void computeBBox(OBJECT * , assist::gl::BoundingBox & ) {}

    inline OBJECT * getThis() {  return m_object; }

    core::BaseNode::WPtr getNode() override { return m_node; }

    const std::string getFullName() override { return getClassName() + ":" + getObjectName(); }

    const std::string getClassName() override {
        if (m_object==NULL) return std::string("Invalid");
        return m_object->getClassName();
    }

    const std::string getObjectName() {
        if (m_object==NULL) return std::string("Invalid");
        return m_object->getName();
    }

protected:
    inline void initObject(core::BaseNode::WPtr node, OBJECT * obj) {
        m_node = node;
        m_object = obj;
//        setName(obj->getName());
    }

private:
    core::BaseNode::WPtr m_node;
    OBJECT * m_object;
};

//class VisualModelContainer  : public BaseVisualModel {
//public:
//    typedef std::shared_ptr<VisualModelContainer> SPtr;

//    VisualModelContainer(BaseVisualModel * obj) : m_object(obj) {}

//    virtual BaseVisualModel * getVisualModel() { return m_object; }

//    void computeBBox(assist::gl::BoundingBox & c) final { m_object->computeBBox(c); }

//    void draw(BaseCamera * c) final { m_object->draw(c); }


//private:
//    BaseVisualModel * m_object;
//};

}

