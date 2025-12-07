#pragma once

#include <assist/core/model/nodes/DataNode.h>
//#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/type/BoundingBox.h>
// #include <assist/xml/XmlLoader.h>

namespace assist::gl {

//class BaseCamera;
class DisplayFlag {
public:

    friend inline std::istream& operator>>(std::istream& in,  DisplayFlag & map) {
        std::string tempVal;

        map.m_flags.clear();
        while(std::getline(in, tempVal, ' '))
        {
            map.m_flags[tempVal] = true;
        }
        return in;
    }

    friend inline std::ostream& operator<<(std::ostream& out, const DisplayFlag& map) {
        for(auto & item : map.m_flags)
            if(item.second)
                out<<item.first<<" ";
        return out;
    }


    bool getFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        if (it==m_flags.cend()) return false;
        return it->second;
    }

    void setFlag(const std::string & str,bool v) {
        m_flags[str] = v;
    }

    bool hasFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        return it!=m_flags.cend();
    }

private:
    std::map<std::string,bool> m_flags;
};

class BaseVisualModel;

class BaseVisualModelIterator {
public:
    typedef std::shared_ptr<BaseVisualModelIterator> SPtr;

    class BaseVisualContainer {
    public:
        typedef std::shared_ptr<BaseVisualModelIterator> SPtr;

        virtual BaseVisualModel * get() = 0;

        virtual bool end() = 0;

        virtual void next() = 0;
    };

    class EmptyVisualContainer : public BaseVisualContainer {
    public:

        BaseVisualModel * get() override { return NULL; }

        bool end() override { return true; }

        void next() override {}
    };

    template<class T>
    class VisualContainerVec : public BaseVisualContainer {
    public:

        VisualContainerVec(std::vector<T*> & vec)
        : m_data(vec)
        , m_id(0) {}

        BaseVisualModel * get() override { return m_data[m_id]; }

        bool end() override { return m_id>=m_data.size(); }

        void next() { m_id++; }

    private:
        std::vector<T*> & m_data;
        unsigned m_id;
    };

    template<class T>
    class VisualContainerSet : public BaseVisualContainer {
    public:

        VisualContainerSet(std::set<T*> & vec)
        : m_data(vec) {
            m_it = m_data.cbegin();
        }

        BaseVisualModel * get() override { return (*m_it); }

        bool end() override { return m_it == m_data.cend(); }

        void next() override { m_it++; }

    private:
        typename std::set<T*> & m_data;
        typename std::set<T*>::const_iterator m_it;
    };


    static BaseVisualModelIterator::SPtr empty() {
        static BaseVisualModelIterator::SPtr m_visual = NULL;
        // (new EmptyVisualContainer());
        return m_visual;
    }

    template<class T>
    static BaseVisualContainer::SPtr create_container(std::set<T*> & vec) {
        return BaseVisualContainer::SPtr(new VisualContainerSet<T>(vec));
    }

    template<class T>
    static BaseVisualContainer::SPtr create_container(std::vector<T*> & vec) {
        return BaseVisualContainer::SPtr(new VisualContainerVec<T>(vec));
    }

    BaseVisualModel * get() {
        return m_containers[m_container_id]->get();
    }

    bool end() {
        if (m_container_id>=m_containers.size()) return true;
        if (m_container_id<m_containers.size()-1) return false;
        const auto& current_container = m_containers[m_container_id];
        return current_container->end();
    }

    void next() {
        if (m_container_id>=m_containers.size()) return;

        const auto& current_container = m_containers[m_container_id];
        current_container->next();

        if (current_container->end()) {
            m_container_id++;
            while(m_container_id<m_containers.size() && m_containers[m_container_id]->end()) {
                m_container_id++;
            }
        }
    }

    const std::vector<BaseVisualContainer::SPtr> & getContainers() { return m_containers; }

private:
    std::vector<BaseVisualContainer::SPtr> m_containers;
    unsigned m_container_id;


    BaseVisualModelIterator(std::vector<BaseVisualContainer::SPtr> c)
    : m_containers(c) {
        //Point to the first container not empty
        m_container_id=0;
        while(m_container_id<m_containers.size() && m_containers[m_container_id]->end()) {
            m_container_id++;
        }
    }
};



class BaseVisualModel : public assist::core::InternalData {
    friend class VisulFactory;
public:

    typedef std::shared_ptr<BaseVisualModel> SPtr;
    typedef std::weak_ptr<BaseVisualModel> WPtr;

    Params<bool> d_show;

    BaseVisualModel()
    : d_show(initParams(&d_show, true, "show","Show the object"))
    {}

    void computeBBox() {
        m_bbox.clear();
        computeBBox(m_bbox);
    }

    virtual void computeBBox(assist::gl::BoundingBox &) {}

    virtual void preDraw(const DisplayFlag * /*cam*/) {}

    virtual void draw(const DisplayFlag * /*c*/) {}

    virtual void drawTransparent(const DisplayFlag * /*cam*/) {}

    virtual void postDraw(const DisplayFlag * /*cam*/) {}

    virtual void init() {}

    const BoundingBox & getBBox() { return m_bbox; }

    virtual core::InternalDataOwner * getOwner() { return NULL; }

    virtual std::string getFullName() const = 0;

    // virtual BaseVisualModelIterator::SPtr getChildIterator() = 0;

    // return ConnectableIterator::SPtr(new ConnectableIterator({ConnectableIterator::create_container(m_data_out),
    //                                                               ConnectableIterator::create_container(m_links_input),
    //                                                               ConnectableIterator::create_container(m_links_output),
    //                                                               ConnectableIterator::create_container(m_links_inoutput),
    //                                                               ConnectableIterator::create_container(m_links_listinput),
    //                                                               ConnectableIterator::create_container(m_links_signal_in),
    //                                                               ConnectableIterator::create_container(m_signals_out)}));

protected:
    BoundingBox m_bbox;
};

template<class OBJECT>
class VisualModel : public BaseVisualModel {
    friend class VisualFactory;
public:

    typedef OBJECT INTERNAL_OBJECT;

    VisualModel(OBJECT * obj)
    : m_object(obj) {}

    inline OBJECT * getThis() {  return m_object; }

    std::string getFullName() const override { return getClassName() + ":" + m_object->getName(); }

    core::InternalDataOwner * getOwner() override { return m_object; }

private:
    OBJECT * m_object;
};


}

