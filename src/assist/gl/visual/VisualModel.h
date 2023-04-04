#pragma once

#include <assist/core/model/DataNode.h>
//#include <assist/core/data/VisualParams.h>
#include <assist/gl/type/BoundingBox.h>
//#include <assist/gl/GlEvent.h>
#include <assist/core/visual/ImGuiWindow.h>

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

    VisualModel(core::BaseDataContainer * obj) : m_object(obj) {}

    virtual void draw(OBJECT * obj) = 0;

    virtual void computeBBox(OBJECT * obj, BoundingBox * /*boox*/) = 0;

    void draw() override final { draw(reinterpret_cast<OBJECT*>(m_object->getValueVoid())); }

    void computeBBox(BoundingBox * bbox) override final { computeBBox(reinterpret_cast<OBJECT*>(m_object->getValueVoid()),bbox); }

//	OBJECT * getOwner() override { return m_object; }

private:
	core::BaseDataContainer * m_object;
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

