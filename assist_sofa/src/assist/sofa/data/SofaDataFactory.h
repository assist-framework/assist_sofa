#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/Links.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::sofaplugin {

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
class DataFromSofa_Copy : public DataSofa {
public:

    DataFromSofa_Copy(std::string type,core::TaskNode * own)
    : m_type(type)
	, m_owner(own)
	, m_flowData(own->core::TaskNode::initLink(&m_flowData,"data","Data out"))
    , m_dataSofa(NULL) {
//        m_flowData.setName("data");
//        m_flowData.setOption(core::LinkOption::REQUIRED);
//        m_flowData.setOwner(own);
        c_callback.addCallback([=]() { update(); });
    }

    void setData(sofa::core::objectmodel::BaseData * data) {
        if (auto tdata = dynamic_cast<sofa::core::objectmodel::Data<SOFA_T>*>(data)) {
            if (m_dataSofa) c_callback.delInput(m_dataSofa);

            m_dataSofa = tdata;
            c_callback.addInput(m_dataSofa);

            update();
        } else {
            std::cerr << "Cannot set data of type " << data->getValueTypeString() << " to a flowdata of type " << m_type << std::endl;
        }
    }

    void update () {

		core::helper::AdvancedTimer::stepBegin(m_owner->getName());
        if (!m_flowData.isConnected() || !m_flowData.getOwner()->linksSatisfied()) return;

        fromSofa<FLOW_T,SOFA_T>(m_flowData->beginEdit(),m_dataSofa->getValue());
        m_flowData->endEdit();
		core::helper::AdvancedTimer::stepEnd(m_owner->getName());

    }

private:
    std::string m_type;
	core::TaskNode * m_owner;
    core::DataLinkOut<FLOW_T> m_flowData;
    sofa::core::objectmodel::Data<SOFA_T> * m_dataSofa;
    sofa::core::objectmodel::DataCallback c_callback;
};

template<class FLOW_T,class SOFA_T>
class DataToSofa_Copy : public DataSofa, public core::BaseDataContainer::Listener {
public:

    DataToSofa_Copy(std::string type,core::TaskNode * own)
    : m_type(type)
	, m_owner(own)
	, m_flowData(own->core::TaskNode::initLink(&m_flowData,"data","Data out"))
    , m_dataSofa(NULL)
    {
		m_flowData.addListener(this);
        m_flowData.addOption(core::LinkOption::REQUIRED);
    }

	~DataToSofa_Copy()
	{
		m_flowData.delListener(this);
	}

	virtual void notify_data_change()
	{
		core::helper::AdvancedTimer::stepBegin(m_owner->getName());

        if (!m_flowData.getOwner()->linksSatisfied()) return;
        if (!m_dataSofa) return;

		toSofa(m_flowData.getValue(),*m_dataSofa->beginEdit());
		m_dataSofa->endEdit();
		core::helper::AdvancedTimer::stepEnd(m_owner->getName());

	};

	virtual void notify_data_deleted()
	{


    } ;

    void setData(sofa::core::objectmodel::BaseData * data) {
        if (auto tdata = dynamic_cast<sofa::core::objectmodel::Data<SOFA_T>*>(data)) {
            m_dataSofa = tdata;
			notify_data_change();
        } else {
            std::cerr << "Cannot set data of type " << data->getValueTypeString() << " to a flowdata of type " << m_type << std::endl;
        }
    }

private:
    std::string m_type;
	core::TaskNode * m_owner;
	core::DataLinkIn<FLOW_T> m_flowData;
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

        virtual DataSofa::SPtr createFromSofa(std::string sofa_type,core::TaskNode * o) = 0;

        virtual DataSofa::SPtr createToSofa(std::string sofa_type,core::TaskNode * o) = 0;
    };

    template<class FLOW_T,class SOFA_T>
    class Creator_Copy : public BaseCreator {
    public:
        Creator_Copy() {}

        DataSofa::SPtr createFromSofa(std::string sofa_type,core::TaskNode * o) override {
            return DataSofa::SPtr(new DataFromSofa_Copy<FLOW_T,SOFA_T>(sofa_type,o));
        }

        DataSofa::SPtr createToSofa(std::string sofa_type,core::TaskNode * o) override {
            std::cerr << "DataToSofa_Cast is not implemented I use copy instead " << std::endl;
            return DataSofa::SPtr(new DataToSofa_Copy<FLOW_T,SOFA_T>(sofa_type,o));
        }
    };

    template<class FLOW_T,class SOFA_T>
    class Creator_Cast : public BaseCreator {
    public:
        Creator_Cast() {}

        DataSofa::SPtr createFromSofa(std::string sofa_type,core::TaskNode * o) override {
            return DataSofa::SPtr(new DataFromSofa_Copy<FLOW_T,SOFA_T>(sofa_type,o));
        }

        DataSofa::SPtr createToSofa(std::string sofa_type,core::TaskNode * o) override {
            std::cerr << "DataToSofa_Cast is not implemented I use copy instead " << std::endl;
            return DataSofa::SPtr(new DataToSofa_Copy<FLOW_T,SOFA_T>(sofa_type,o));
        }
    };

    class RegisterClass {
    public:

        template<class FLOW_T,class SOFA_T>
        static RegisterClass add_copy(std::string typeName) {
//            sofa::core::objectmodel::Data<SOFA_T> d;
//            bool (*func)(sofa::core::objectmodel::BaseData*) = &can_cast<SOFA_T>;
            getFactory()->m_creators[typeName] = BaseCreator::SPtr(new Creator_Copy<FLOW_T,SOFA_T>());

            getFactory()->m_keys.push_back(typeName);

            return RegisterClass();
        }

        template<class FLOW_T,class SOFA_T>
        static RegisterClass add_cast(std::string typeName) {
//            sofa::core::objectmodel::Data<SOFA_T> d;
//            bool (*func)(sofa::core::objectmodel::BaseData*) = &can_cast<SOFA_T>;
            getFactory()->m_creators[typeName] = BaseCreator::SPtr(new Creator_Cast<FLOW_T,SOFA_T>());

            getFactory()->m_keys.push_back(typeName);

            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static DataSofa::SPtr createFromSofaData(std::string sofa_type,core::TaskNode * container) {
        auto it = getFactory()->m_creators.find(sofa_type);
//        while(it!=getFactory()->m_creators.end())
//        {
//            if(it->first(data))
//                break;
//            ++it;
//        }
//        if (it == getFactory()->m_creators.end()) {
//            std::cerr << "Cannot create data from sofa with type " << data->getValueTypeString() << ". The type is not registered in the factory !!! " << std::endl;
//            return NULL;
//        }
//        DataSofa::SPtr res = it->second->createFromSofa(container);
//        res->setType(data->getValueTypeString());
        if (it == getFactory()->m_creators.end()) {
            std::cerr << "Cannot create data from sofa with type " << sofa_type << ". The type is not registered in the factory !!! " << std::endl;
            return NULL;
        }

        return it->second->createFromSofa(sofa_type,container);
    }

    static DataSofa::SPtr createToSofaData(std::string sofa_type,core::TaskNode * container) {
        auto it = getFactory()->m_creators.find(sofa_type);
//        auto it = getFactory()->m_creators.begin();
//        while(it!=getFactory()->m_creators.end())
//        {
//            if(it->first(data))
//                break;
//            ++it;
//        }
//        if (it == getFactory()->m_creators.end()) {
//            std::cerr << "Cannot create data from sofa with type " << data->getValueTypeString() << ". The type is not registered in the factory !!! " << std::endl;
//            return NULL;
//        }
//        DataSofa::SPtr res = it->second->createToSofa(container);
//        res->setType(data->getValueTypeString());
        if (it == getFactory()->m_creators.end()) {
            std::cerr << "Cannot create data from sofa with type " << sofa_type << ". The type is not registered in the factory !!! " << std::endl;
            return NULL;
        }

        return it->second->createToSofa(sofa_type,container);;
    }

    static const std::vector<std::string> &  getRegisteredKeys() {
        return getFactory()->m_keys;
    }


private:
    static SofaDataFactory * getFactory();

    std::map<std::string, std::shared_ptr<BaseCreator> > m_creators;
    std::vector<std::string> m_keys;

    SofaDataFactory() {
        m_keys.push_back("");
    }
};

}
