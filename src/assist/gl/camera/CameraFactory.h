#pragma once
//#include <assist/core/type/BoundingBox.h>

#include <assist/gl/camera/BaseCamera.h>
#include <map>

namespace assist::gl {

class CameraFactory
{
public:

    class BaseCreator
	{
	public:
		typedef std::shared_ptr <BaseCreator> SPtr;

        virtual BaseCamera::SPtr create() = 0;
	};

	template<class CAMERA>
	class Creator : public BaseCreator
	{
	public:

		Creator()
		{}

        virtual BaseCamera::SPtr create() override {
            auto res = new CAMERA();
            res->initName();
            return BaseCamera::SPtr(res);
        }
	};


	class RegisterClass
	{
	public:

        template<class CAMERA>
        static BaseCamera::SPtr create() {
            return BaseCamera::SPtr(new CAMERA());
        }

		template<class CAMERA>
		static RegisterClass add(std::string typeName)
		{
            getFactory()->m_camera_key.push_back(typeName);
            getFactory()->m_camera_creator.push_back(&RegisterClass::create<CAMERA>);
            return RegisterClass();
		}

		operator int()
		{ return 0; }
    };

    static BaseCamera::SPtr create(std::string cam_type)
    {
//        auto it = getFactory()->m_creators.find(cam_type);
//        if (it == getFactory()->m_creators.end())
//        {
//            std::cerr << "Cannot create camera of type " << cam_type << " is not registered in the camera factory !!! "
//                      << std::endl;
//            return NULL;
//        }
//        return it->second->create();
        for (unsigned i=0;i<getFactory()->m_camera_key.size();i++) {
            if (getFactory()->m_camera_key[i] == cam_type)
                return getFactory()->m_camera_creator[i]();
        }
    }

//    static const std::map <std::string, std::shared_ptr<BaseCreator> > & getMap() {
//        return getFactory()->m_creators;
//    }

    static BaseCamera::SPtr createCamera(unsigned id) {
//        if (id < CameraFactory::getRegisteredKeys().size())
//            return CameraFactory::createCamera(CameraFactory::getRegisteredKeys()[id]);
//        auto it = m_avail_camera.begin();
//        id -= CameraFactory::getRegisteredKeys().size();
//        while (id>0) it++;
//        return *it;

        if (id<getFactory()->m_camera_creator.size()) {
            auto c = getFactory()->m_camera_creator[id]();
            c->m_dynamic = true;
            return c;
        }
        return NULL;
    }


    static const std::vector<std::string> & getCameraKeys(){
        return getFactory()->m_camera_key;
    }

private:
    static CameraFactory * getFactory();

//    std::map <std::string, std::shared_ptr<BaseCreator> > m_creators;

    std::vector<std::string> m_camera_key;
    std::vector<std::function<BaseCamera::SPtr()>> m_camera_creator;
};

}
