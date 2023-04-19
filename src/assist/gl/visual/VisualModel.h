#pragma once

#include <assist/core/model/DataNode.h>
//#include <assist/core/data/VisualParams.h>
#include <assist/gl/type/BoundingBox.h>
//#include <assist/gl/GlEvent.h>

namespace assist::gl {

class BaseVisualModel : public assist::core::InternalDataContainer::InternalDataWithParams {
public:


    virtual void computeBBox(BoundingBox * /*boox*/) = 0;

	virtual void draw() = 0;

//    virtual BaseObject * getOwner() { return this; }

//    virtual void mousePressEvent(MouseEvent /*e*/) {}

//    virtual void mouseReleaseEvent(MouseEvent /*e*/) {}
//
//    virtual void wheelEvent ( WheelEvent /*e*/) {}
//
//    virtual void mouseMoveEvent(MouseEvent /*e*/) {}

};

template<class OBJECT>
class VisualModel : public BaseVisualModel {
public:

	VisualModel(core::BaseDataContainer * obj)
	: m_object(reinterpret_cast<OBJECT*>(obj->getValueVoid())) {}

	virtual void draw() { draw(getThis()); }

	virtual void computeBBox(BoundingBox * bbox) { computeBBox(getThis(),bbox); }

	virtual void draw(OBJECT * /*obj*/) {}

	virtual void computeBBox(OBJECT * /*obj*/, BoundingBox * /*boox*/) {}

	inline OBJECT * getThis() {  return m_object; }

private:
    OBJECT* m_object;
};

class VisualModelContainer  : public BaseVisualModel {
public:
	typedef std::shared_ptr<VisualModelContainer> SPtr;

	VisualModelContainer(BaseVisualModel * obj) : m_object(obj) {}

	virtual BaseVisualModel * getVisualModel() { return m_object; }

    void computeBBox(BoundingBox * bbox) final { m_object->computeBBox(bbox); } ;

    void draw() final { m_object->draw(); };


private:
	BaseVisualModel * m_object;
};

}

