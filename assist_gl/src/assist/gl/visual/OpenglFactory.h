#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::gl {

struct OpenglFactoryTag {

    static BaseVisualModel* defaultHandler(void * /*data*/, const std::type_info & /*runtime_type*/) {
        return NULL;
    }


    // Factory pour le SAVE de n’importe quel type T
    class Factory : public assist::core::TreeFactory<
        OpenglFactoryTag,    // Tag unique
        BaseVisualModel*           // RETURN
    > {
    public:

        class RegisterGL {
        public:

            RegisterGL() {}

            template<class INTERNAL_OBJECT,class WIDGET>
            static BaseVisualModel* create_gl(INTERNAL_OBJECT * d) {
                auto w = new WIDGET(d);
                return w;
            }

            template<class WIDGET>
            RegisterGL add() {
                typedef typename WIDGET::INTERNAL_OBJECT INTERNAL_OBJECT;
                Factory::add<INTERNAL_OBJECT>(&create_gl<INTERNAL_OBJECT,WIDGET>);
                return RegisterGL();
            }

            operator int() { return 0; }
        };
    };
};

using OpenglFactory = OpenglFactoryTag::Factory;

// Cached placeholder preserving the owner and its graph without drawing geometry.
class EmptyVisualModel : public OwnerVisualModel {
public:
    explicit EmptyVisualModel(core::InternalDataOwner * owner) : m_object(owner) {}

    core::InternalDataOwner * getOwner() override { return m_object; }

    const char * getName() const override {
        if (auto * node = dynamic_cast<core::BaseNode *>(m_object)) return node->getName();
        return "";
    }

    std::string getGlClassName() const override { return "EmptyVisualModel"; }

    bool isEmpty() const override { return true; }

    std::string getClassName() const override {
        return core::helper::NameDecoder::decodeClassName(typeid(*m_object));
    }

private:
    core::InternalDataOwner * m_object;
};

inline BaseVisualModel * to_gl(core::InternalDataOwner * d) {
   if (!d) return nullptr;
   if (auto w = d->internalData().template get<BaseVisualModel>()) return w;

   auto widget = OpenglFactory::invoke(d);
   if (!widget) widget = new EmptyVisualModel(d);
   d->internalData().set<BaseVisualModel>(widget);
   return widget;
}

template<class T>
inline BaseVisualModel * to_gl(std::shared_ptr<T> d) { return to_gl(d.get()); }



}
