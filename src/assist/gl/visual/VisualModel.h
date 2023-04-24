#pragma once

#include <assist/core/model/DataNode.h>
//#include <assist/gl/camera/BaseCamera.h>

namespace assist::gl {

class BaseCamera;

class BaseVisualModel : public assist::core::InternalDataContainer::InternalDataWithParams {
public:


    virtual void computeBBox(BaseCamera * c) = 0;

    virtual void draw(BaseCamera * c) = 0;

};

template<class OBJECT>
class VisualModel : public BaseVisualModel {
public:

	VisualModel(core::BaseDataContainer * obj)
	: m_object(reinterpret_cast<OBJECT*>(obj->getValueVoid())) {}

    virtual void draw(BaseCamera * c) { draw(getThis(),c); }

    virtual void computeBBox(BaseCamera * c) { computeBBox(getThis(),c); }

    virtual void draw(OBJECT * ,BaseCamera * ) {}

    virtual void computeBBox(OBJECT * , BaseCamera * ) {}

	inline OBJECT * getThis() {  return m_object; }

private:
    OBJECT* m_object;
};

class VisualModelContainer  : public BaseVisualModel {
public:
	typedef std::shared_ptr<VisualModelContainer> SPtr;

	VisualModelContainer(BaseVisualModel * obj) : m_object(obj) {}

	virtual BaseVisualModel * getVisualModel() { return m_object; }

    void computeBBox(BaseCamera * c) final { m_object->computeBBox(c); }

    void draw(BaseCamera * c) final { m_object->draw(c); }


private:
	BaseVisualModel * m_object;
};

}

