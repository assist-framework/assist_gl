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

    static BaseInteraction::SPtr create(std::string cam_type) {
        for (unsigned i=0;i<getFactory()->m_registered_keys.size();i++) {
            if (getFactory()->m_registered_keys[i] == cam_type)
                return getFactory()->m_interaction_creator[i]();
        }
        return NULL;
    }

    static const std::vector<std::string> & getRegisteredKeys() {
        return getFactory()->m_registered_keys;
    }

    static BaseInteraction::SPtr createInteraction(unsigned id) {
        if (id<getFactory()->m_registered_keys.size()) {
            auto c = getFactory()->m_interaction_creator[id]();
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
