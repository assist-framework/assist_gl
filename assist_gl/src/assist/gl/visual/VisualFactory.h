#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::gl {

//class VisualFactory {
//public:

//    class BaseCreator {
//    public:
//        typedef std::shared_ptr<BaseCreator> SPtr;

//        virtual bool canCreate(core::BaseNode::WPtr ) = 0;

//        virtual BaseVisualModel::SPtr create(core::BaseNode::WPtr ) = 0;
//    };

//    template<class OBJECT,class VISUAL_OBJECT>
//    class Creator : public BaseCreator {
//    public:

//        bool canCreate(core::BaseNode::WPtr d) override {
//            auto node = d.lock();
//            if (!node) return false;

//            return node->canCast(typeid(OBJECT));
//        }

//        BaseVisualModel::SPtr create(core::BaseNode::WPtr t) override {
//            auto node = t.lock();
//            if (!node) return NULL;

//            OBJECT * obj = core::helper::AbiCast::abi_dynamic_cast<OBJECT>(node->toBase(),typeid(assist::core::Base));
//            if (!obj) return NULL;

//            VISUAL_OBJECT * res = new VISUAL_OBJECT();
//            res->m_node = t;
//            res->m_object = obj;

//            res->init();

//            return BaseVisualModel::SPtr(res);
//        }
//    };

//    static VisualFactory * getFactory();

//    class RegisterClass {
//    public:

//        template<class OBJECT,class VISUAL_OBJECT>
//        static RegisterClass add_gl() {
//            getFactory()->m_creators.push_back(BaseCreator::SPtr(new Creator<OBJECT,VISUAL_OBJECT>()));
//            return RegisterClass();
//        }

//        operator int() { return 0; }
//    };

//    static BaseVisualModel::SPtr create(core::BaseNode::WPtr d) {
//        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
//            if (getFactory()->m_creators[i]->canCreate(d)) {
//                return getFactory()->m_creators[i]->create(d);
//            }
//        }

//        return NULL;
//    }

//private:
//    std::vector<BaseCreator::SPtr> m_creators;

//    VisualFactory() {}
//};

struct VisualFactoryTag {

    static BaseVisualModel* defaultHandler(void * /*data*/, const std::type_info & /*runtime_type*/, BaseVisualModel*) {
        return NULL;
    }

};

// Factory pour le SAVE de n’importe quel type T
class VisualFactory : public assist::core::TreeFactory<
    struct VisualFactoryTag,    // Tag unique
    BaseVisualModel*,           // RETURN
    BaseVisualModel*            // ARGUMENT (parent)
> {
public:

    class RegisterClass {
    public:

        RegisterClass() {}

        template<class INTERNAL_OBJECT,class WIDGET>
        static BaseVisualModel* create_gl(INTERNAL_OBJECT * d,BaseVisualModel * parent) {
            return new WIDGET(d,parent);
        }

        template<class WIDGET>
        RegisterClass add_gl() {
            typedef typename WIDGET::INTERNAL_OBJECT INTERNAL_OBJECT;
            VisualFactory::add<INTERNAL_OBJECT>(&create_gl<INTERNAL_OBJECT,WIDGET>);
            return RegisterClass();
        }

        operator int() { return 0; }
    };
};

inline BaseVisualModel * get_gl(core::InternalDataOwner * d,BaseVisualModel * parent) {
   auto w = d->internalData().template get<BaseVisualModel>();
   if (w!=NULL) return w.get();

   auto widget = VisualFactory::invoke(d,parent);
   if (widget == NULL) return NULL;

   BaseVisualModel::SPtr sptr(widget);
   d->internalData().set<BaseVisualModel>(sptr);

   return sptr.get();
}

template<class T>
inline BaseVisualModel * get_gl(std::shared_ptr<T> d,BaseVisualModel * parent) { return get_gl(d.get(),parent); }




template<class OBJECT>
class VisualModel : public BaseVisualModelOwner {
    friend class VisualFactory;
public:

    typedef OBJECT INTERNAL_OBJECT;

    VisualModel(OBJECT * obj, BaseVisualModel * parent)
    : BaseVisualModelOwner(parent)
    , m_object(obj) {
        // Vérification à la compilation si OBJECT hérite de core::ParamsContainer
        if constexpr (std::is_base_of_v<core::ParamsContainer, OBJECT>) {
            for (auto it = m_object->getParams().cbegin(); it != m_object->getParams().cend(); ++it) {
                auto v = VisualFactory::invoke(*it, this);
                if (v) v->d_show.setValue(false);
            }
        }
    }

    inline OBJECT * getThis() {  return m_object; }

    const char * getName() const override { return m_object->getName(); }

    core::InternalDataOwner * getOwner() { return m_object; }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(OBJECT)); }

    std::string getGlClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

protected:
    OBJECT * m_object;
};

}
