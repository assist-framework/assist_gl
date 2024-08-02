#pragma once

#include <assist/gl/interaction/BaseInteraction.h>
#include <map>

namespace assist::gl {

class InteractionFactory {
public:

    class BaseCreator
	{
	public:
		typedef std::shared_ptr <BaseCreator> SPtr;

        virtual BaseInteraction::SPtr create() = 0;
	};

    template<class INTERACTION>
    class Creator : public BaseCreator {
	public:
        Creator() {}

        virtual BaseInteraction::SPtr create() override {
            BaseInteraction::SPtr res(new INTERACTION());
            return res;
        }
	};


	class RegisterClass
	{
	public:

        template<class INTERACTION>
        static BaseInteraction::SPtr create() {
            return BaseInteraction::SPtr(new INTERACTION());
        }

        template<class INTERACTION>
        static RegisterClass add()
        {
            std::string typeName = core::helper::NameDecoder::decodeClassName(typeid(INTERACTION));
            getFactory()->m_interaction_creator.push_back(&RegisterClass::create<INTERACTION>);
            getFactory()->m_registered_keys.push_back(typeName);
            return RegisterClass();
		}

		operator int()
		{ return 0; }
    };

//    static BaseInteraction::SPtr create(std::string cam_type) {
//		auto it = getFactory()->m_creators.find(cam_type);
//		if (it == getFactory()->m_creators.end())
//		{
//            std::cerr << "Cannot create interaction of type " << cam_type << " is not registered in the interaction factory !!! "
//					  << std::endl;
//			return NULL;
//		}
//        return it->second->create();
//    }

//    static const std::map <std::string, std::shared_ptr<BaseCreator> > & getMap() {
//        return getFactory()->m_interaction_creator;
//    }

    static const std::vector<std::string> & getRegisteredKeys() {
        return getFactory()->m_registered_keys;
    }

    static BaseInteraction::SPtr createInteraction(unsigned id) {
//        if (id < CameraFactory::getRegisteredKeys().size())
//            return CameraFactory::createCamera(CameraFactory::getRegisteredKeys()[id]);
//        auto it = m_avail_camera.begin();
//        id -= CameraFactory::getRegisteredKeys().size();
//        while (id>0) it++;
//        return *it;

        if (id<getFactory()->m_registered_keys.size()) {
            auto c = getFactory()->m_interaction_creator[id]();
            c->m_dynamic = true;
            return c;
        }
        return NULL;
    }


private:
    static InteractionFactory *getFactory();

//    std::map <std::string, std::shared_ptr<BaseCreator> > m_creators;

    std::vector<std::string> m_registered_keys;
    std::vector<std::function<BaseInteraction::SPtr()>> m_interaction_creator;
};

}
