#pragma once
//#include <assist/core/type/BoundingBox.h>

#include <assist/gl/camera/BaseCamera.h>
#include <map>

namespace assist::gl
{

class CameraFactory
{
public:

    class BaseCreator
	{
	public:
		typedef std::shared_ptr <BaseCreator> SPtr;

		virtual BaseCamera::SPtr createCamera() = 0;
	};

	template<class CAMERA>
	class Creator : public BaseCreator
	{
	public:

		Creator()
		{}

        virtual BaseCamera::SPtr createCamera() override {
            return BaseCamera::SPtr(new CAMERA());
        }
	};


	class RegisterClass
	{
	public:

		template<class CAMERA>
		static RegisterClass add(std::string typeName)
		{
			getFactory()->m_creators[typeName] = BaseCreator::SPtr(new Creator<CAMERA>());
            getFactory()->m_keys.push_back(typeName);
            return RegisterClass();
		}

		operator int()
		{ return 0; }
    };

    static BaseCamera::SPtr createCamera(std::string cam_type)
	{
		auto it = getFactory()->m_creators.find(cam_type);
		if (it == getFactory()->m_creators.end())
		{
			std::cerr << "Cannot create camera of type " << cam_type << " is not registered in the camera factory !!! "
					  << std::endl;
			return NULL;
		}
        auto res = it->second->createCamera();
        res->initName();
        return res;
    }

    static const std::vector <std::string> &getRegisteredKeys()
    {
        return getFactory()->m_keys;
	}

private:
	static CameraFactory *getFactory();

    std::map <std::string, std::shared_ptr<BaseCreator> > m_creators;
    std::vector <std::string> m_keys;
};

}
