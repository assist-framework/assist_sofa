#pragma once

#include <ros2/sofaplugin/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>

namespace ros2::sofaplugin {

template<class FLOW_T,class SOFA_T>
void fromSofa(FLOW_T & d_flow,const SOFA_T & d_sofa) { d_flow = d_sofa; }

template<class FLOW_T,class SOFA_T>
void toSofa(const FLOW_T & d_flow,SOFA_T & d_sofa) { d_sofa = d_flow; }


class DataSofa {
public:

    typedef std::shared_ptr<DataSofa> SPtr;

    virtual void setData(sofa::core::objectmodel::BaseData *) = 0;

    inline std::string getType() { return m_type;}

    inline void setType(std::string t) { m_type = t; }

private:
    std::string m_type;
};

template<class FLOW_T,class SOFA_T>
class DataFromSofa_Copy : public flow::Data<FLOW_T>, public DataSofa {
public:

    DataFromSofa_Copy(flow::BaseObject * own)
    : m_dataSofa(NULL) {
        this->setName("sofa");
        this->setOption(flow::DataOption::OUT);
        this->setOwner(own);
        c_callback.addCallback([=]() { notifyEndEdit(); });
    }

    void setData(sofa::core::objectmodel::BaseData * data) {
        if (auto tdata = dynamic_cast<sofa::core::objectmodel::Data<SOFA_T>*>(data)) {
            if (m_dataSofa) c_callback.delInput(m_dataSofa);

            m_dataSofa = tdata;
            c_callback.addInput(m_dataSofa);

            notifyEndEdit();
        } else {
            std::cerr << "Cannot set data of type " << data->getValueTypeString() << " to a flowdata of type " << this->getValueTypeString() << std::endl;
        }
    }

    void notifyEndEdit() {
        fromSofa<FLOW_T,SOFA_T>(this->m_value,m_dataSofa->getValue());
        flow::Data<FLOW_T>::notifyEndEdit();
    }

private:
    sofa::core::objectmodel::Data<SOFA_T> * m_dataSofa;
    sofa::core::objectmodel::DataCallback c_callback;
};

template<class FLOW_T,class SOFA_T>
class DataToSofa_Copy : public flow::Data<FLOW_T>, public DataSofa {
public:

    DataToSofa_Copy(flow::BaseObject * own)
    : m_dataSofa(NULL) {
        this->setName("sofa");
        this->setOption(flow::DataOption::IN);
        this->setOwner(own);
    }

    void setData(sofa::core::objectmodel::BaseData * data) {
        if (auto tdata = dynamic_cast<sofa::core::objectmodel::Data<SOFA_T>*>(data)) {
            m_dataSofa = tdata;
        } else {
            std::cerr << "Cannot set data of type " << data->getValueTypeString() << " to a flowdata of type " << this->getValueTypeString() << std::endl;
        }
    }

    void updateToSofa() {
        if (!m_dataSofa) return;

        toSofa(this->getValue(),*m_dataSofa->beginEdit());
        m_dataSofa->endEdit();
    }

    void notifyEndEdit() override{
        updateToSofa();
        flow::Data<FLOW_T>::notifyEndEdit();
    }

private:
    sofa::core::objectmodel::Data<SOFA_T> * m_dataSofa;
};

class SofaDataFactory {
public:

    template<class T>
    static bool can_cast(sofa::core::objectmodel::BaseData* d)
    {
        return dynamic_cast<sofa::core::objectmodel::Data<T> *>(d);
    }

    class BaseCreator {
    public:
        typedef std::shared_ptr<BaseCreator> SPtr;

        virtual DataSofa::SPtr createFromSofa(flow::BaseObject * o) = 0;

        virtual DataSofa::SPtr createToSofa(flow::BaseObject * o) = 0;
    };

    template<class FLOW_T,class SOFA_T>
    class Creator_Copy : public BaseCreator {
    public:
        Creator_Copy() {}

        DataSofa::SPtr createFromSofa(flow::BaseObject * o) override {
            return DataSofa::SPtr(new DataFromSofa_Copy<FLOW_T,SOFA_T>(o));
        }

        DataSofa::SPtr createToSofa(flow::BaseObject * o) override {
            return DataSofa::SPtr(new DataToSofa_Copy<FLOW_T,SOFA_T>(o));
        }
    };

    template<class FLOW_T,class SOFA_T>
    class Creator_Cast : public BaseCreator {
    public:
        Creator_Cast() {}

        DataSofa::SPtr createFromSofa(flow::BaseObject * o) override {
            return DataSofa::SPtr(new DataFromSofa_Copy<FLOW_T,SOFA_T>(o));
        }

        DataSofa::SPtr createToSofa(flow::BaseObject * o) override {
            return DataSofa::SPtr(new DataFromSofa_Copy<FLOW_T,SOFA_T>(o));
        }
    };

    class RegisterClass {
    public:

        template<class FLOW_T,class SOFA_T>
        static RegisterClass add_copy() {
            sofa::core::objectmodel::Data<SOFA_T> d;
            bool (*func)(sofa::core::objectmodel::BaseData*) = &can_cast<SOFA_T>;
            getFactory()->m_creators[func] = BaseCreator::SPtr(new Creator_Copy<FLOW_T,SOFA_T>());

            return RegisterClass();
        }

        template<class FLOW_T,class SOFA_T>
        static RegisterClass add_cast() {
            sofa::core::objectmodel::Data<SOFA_T> d;
            bool (*func)(sofa::core::objectmodel::BaseData*) = &can_cast<SOFA_T>;
            getFactory()->m_creators[func] = BaseCreator::SPtr(new Creator_Cast<FLOW_T,SOFA_T>());

            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static DataSofa::SPtr createFromSofaData(sofa::core::objectmodel::BaseData * data,flow::BaseObject * container) {
        auto it = getFactory()->m_creators.begin();
        while(it!=getFactory()->m_creators.end())
        {
            if(it->first(data))
                break;
            ++it;
        }
        if (it == getFactory()->m_creators.end()) {
            std::cerr << "Cannot create data from sofa with type " << data->getValueTypeString() << ". The type is not registered in the factory !!! " << std::endl;
            return NULL;
        }
        DataSofa::SPtr res = it->second->createFromSofa(container);
        res->setType(data->getValueTypeString());
        return res;
    }

    static DataSofa::SPtr createToSofaData(sofa::core::objectmodel::BaseData * data,flow::BaseObject * container) {
        auto it = getFactory()->m_creators.begin();
        while(it!=getFactory()->m_creators.end())
        {
            if(it->first(data))
                break;
            ++it;
        }
        if (it == getFactory()->m_creators.end()) {
            std::cerr << "Cannot create data from sofa with type " << data->getValueTypeString() << ". The type is not registered in the factory !!! " << std::endl;
            return NULL;
        }
        DataSofa::SPtr res = it->second->createToSofa(container);
        res->setType(data->getValueTypeString());
        return res;
    }

private:
    static SofaDataFactory * getFactory();

    std::map<bool (*)(sofa::core::objectmodel::BaseData*), BaseCreator::SPtr > m_creators;

    SofaDataFactory() {}
};

}
