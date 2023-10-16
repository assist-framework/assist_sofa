#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/Pair.h>
#include <assist/core/factory/TypeConvFactory.h>

namespace assist::sofaplugin {

typedef std::pair<std::string,std::string> sofaFactoryKey;



template<class FLOW_T,class SOFA_T>
void fromSofa(FLOW_T & d_flow,const SOFA_T & d_sofa) { d_flow = d_sofa; }

template<class FLOW_T,class SOFA_T>
void toSofa(const FLOW_T & d_flow,SOFA_T & d_sofa) { d_sofa = d_flow; }


class DataSofa {
public:

    typedef std::shared_ptr<DataSofa> SPtr;

    virtual void setData(sofa::core::objectmodel::BaseData *) = 0;

    virtual const std::string& getSofaDataName() = 0;
    virtual const std::string& getFlowDataName() = 0;

	virtual sofaFactoryKey getTypes() = 0;

    virtual void update () = 0;

};

template<class FLOW_T,class SOFA_T>
class DataFromSofa_Copy : public DataSofa {
public:

    DataFromSofa_Copy(core::TaskNode * own,std::string dataName)
	: m_owner(own)
	, m_flowData(own->core::TaskNode::initLink(&m_flowData,dataName.c_str(),"Data out"))
    , m_dataSofa(NULL) {
//        m_flowData.setName("data");
//        m_flowData.setOption(core::LinkOption::REQUIRED);
//        m_flowData.setOwner(own);
        c_callback.addCallback([=]() { DataFromSofa_Copy::update(); });
    }

    void setData(sofa::core::objectmodel::BaseData * data) {
		if(!data)
		{
			m_dataSofa = NULL;
		}
        else if (auto tdata = dynamic_cast<sofa::core::objectmodel::Data<SOFA_T>*>(data))
		{
            if (m_dataSofa) c_callback.delInput(m_dataSofa);

            m_dataSofa = tdata;
            c_callback.addInput(m_dataSofa);

            update();
        } else {
            std::cerr << "Cannot set data of type " << data->getValueTypeString() << " to a flowdata of type " << getTypes() << std::endl;
        }
    }

    virtual void update() override final;

	virtual sofaFactoryKey getTypes() override final;

    virtual const std::string& getSofaDataName() override final
    {
        return m_dataSofa->getName();
    }

    virtual const std::string& getFlowDataName() override final
    {
        return m_flowData.getName();
    }




private:
	core::TaskNode * m_owner;
    core::DataLinkOut<FLOW_T> m_flowData;
    sofa::core::objectmodel::Data<SOFA_T> * m_dataSofa;
    sofa::core::objectmodel::DataCallback c_callback;
};

template<class FLOW_T,class SOFA_T>
class DataToSofa_Copy : public DataSofa {
public:

    DataToSofa_Copy(core::TaskNode * own,std::string dataName)
    :  m_owner(own)
	, m_flowData(own->core::TaskNode::initLink(&m_flowData,dataName.c_str(),"Data out"))
    , m_dataSofa(NULL)
    {
		installTask();

    }

	~DataToSofa_Copy()
	{
		m_owner->clearLinkFromTasks(&m_flowData);
	}

	virtual void installTask();

	virtual void update() override final;


    void setData(sofa::core::objectmodel::BaseData * data) {
		if(!data)
			m_dataSofa = NULL;
        else if (auto tdata = dynamic_cast<sofa::core::objectmodel::Data<SOFA_T>*>(data)) {
            m_dataSofa = tdata;
            update();
        } else {
            std::cerr << "Cannot set data of type " << data->getValueTypeString() << " to a flowdata of type " << getTypes() << std::endl;
        }
    }

    virtual const std::string& getSofaDataName() override final
    {
        return m_dataSofa->getName();
    }

	virtual const std::string& getFlowDataName() override final
	{
		return m_flowData.getName();
	}

	virtual sofaFactoryKey getTypes() override final;

private:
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

        virtual DataSofa::SPtr createFromSofa(core::TaskNode * o,std::string dataName) = 0;

        virtual DataSofa::SPtr createToSofa(core::TaskNode * o,std::string dataName) = 0;
    };

    template<class FLOW_T,class SOFA_T>
    class Creator_Copy : public BaseCreator {
    public:
        Creator_Copy() {}

        DataSofa::SPtr createFromSofa(core::TaskNode * o,std::string dataName) override {
            return DataSofa::SPtr(new DataFromSofa_Copy<FLOW_T,SOFA_T>(o,dataName));
        }

        DataSofa::SPtr createToSofa(core::TaskNode * o,std::string dataName) override {
            std::cerr << "DataToSofa_Cast is not implemented I use copy instead " << std::endl;
            return DataSofa::SPtr(new DataToSofa_Copy<FLOW_T,SOFA_T>(o,dataName));
        }
    };

    template<class FLOW_T,class SOFA_T>
    class Creator_Cast : public BaseCreator {
    public:
        Creator_Cast() {}

        DataSofa::SPtr createFromSofa(core::TaskNode * o,std::string dataName) override {
            return DataSofa::SPtr(new DataFromSofa_Copy<FLOW_T,SOFA_T>(o,dataName));
        }

        DataSofa::SPtr createToSofa(core::TaskNode * o,std::string dataName) override {
            std::cerr << "DataToSofa_Cast is not implemented I use copy instead " << std::endl;
            return DataSofa::SPtr(new DataToSofa_Copy<FLOW_T,SOFA_T>(o,dataName));
        }
    };

    class RegisterClass {
    public:

        template<class FLOW_T,class SOFA_T>
        RegisterClass add() {

            core::TypeConvFactory::RegisterConversion("")
            .add<FLOW_T,SOFA_T>([](const FLOW_T * in,SOFA_T * out) {
                toSofa<FLOW_T,SOFA_T>(*in,*out);
            });

            core::TypeConvFactory::RegisterConversion("")
            .add<SOFA_T,FLOW_T>([](const SOFA_T * in,FLOW_T * out) {
                fromSofa<FLOW_T,SOFA_T>(*out,*in);
            });

            return *this;
        }

        template<class FLOW_T,class SOFA_T>
        static RegisterClass add_copy() {
			sofaFactoryKey key = computeKey<FLOW_T,SOFA_T>();

			getFactory()->m_creators[key] = BaseCreator::SPtr(new Creator_Copy<FLOW_T,SOFA_T>());
			getFactory()->m_keys.push_back(key);


			getFactory()->m_sofaToFlowConversionMap[key.first].push_back(key.second);
			getFactory()->m_flowToSofaConversionMap[key.second].push_back(key.first);
            return RegisterClass();
        }

        template<class FLOW_T,class SOFA_T>
        static RegisterClass add_cast()
		{
			sofaFactoryKey key = computeKey<FLOW_T,SOFA_T>();

			getFactory()->m_creators[key] = BaseCreator::SPtr(new Creator_Cast<FLOW_T,SOFA_T>());
			getFactory()->m_keys.push_back(key);


			getFactory()->m_sofaToFlowConversionMap[key.first].push_back(key.second);
			getFactory()->m_flowToSofaConversionMap[key.second].push_back(key.first);

            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static DataSofa::SPtr createFromSofaData(const sofaFactoryKey & sofa_type,core::TaskNode * container,std::string dataName = "data") {
        auto it = getFactory()->m_creators.find(sofa_type);

        if (it == getFactory()->m_creators.end()) {
            std::cerr << "Cannot create data from sofa with key " << sofa_type << ". The key is not registered in the factory !!! " << std::endl;
            return NULL;
        }

        return it->second->createFromSofa(container,dataName);
    }

    static DataSofa::SPtr createToSofaData(const sofaFactoryKey & sofa_type,core::TaskNode * container,std::string dataName = "data") {
        auto it = getFactory()->m_creators.find(sofa_type);

        if (it == getFactory()->m_creators.end()) {
            std::cerr << "Cannot create data from sofa with key " << sofa_type << ". The key is not registered in the factory !!! " << std::endl;
            return NULL;
        }

        return it->second->createToSofa(container,dataName);;
    }

	template<class FLOW_T,class SOFA_T>
	static const sofaFactoryKey  computeKey() {
		std::string flow_name = core::helper::NameDecoder::decodeClassName(typeid(FLOW_T));
		std::string flow_template = core::helper::NameDecoder::decodeTemplateName(typeid(FLOW_T));
		if(flow_template.size()) flow_name += "<" + flow_template + ">";
		std::string sofa_name = core::helper::NameDecoder::decodeClassName(typeid(SOFA_T));
		std::string sofa_template = core::helper::NameDecoder::decodeTemplateName(typeid(SOFA_T));
		if(sofa_template.size()) sofa_name += "<" + sofa_template + ">";

		return std::make_pair(sofa_name,flow_name);
    }

    static const std::vector<sofaFactoryKey > &  getRegisteredKeys() {
        return getFactory()->m_keys;
    }

	template<class SOFA_T>
    static const std::vector<std::string > &  getAllPossibleFromSofaConversion()
	{
		std::string sofa_name = core::helper::NameDecoder::decodeClassName(typeid(SOFA_T));
		std::string sofa_template = core::helper::NameDecoder::decodeTemplateName(typeid(SOFA_T));
		if(sofa_template.size()) sofa_name += "<" + sofa_template + ">";

		return getFactory()->m_sofaToFlowConversionMap[sofa_name];
    }

	template<class FLOW_T>
    static const std::vector<std::string >  &  getAllPossibleFromFlowConversion()
	{
		std::string flow_name = core::helper::NameDecoder::decodeClassName(typeid(FLOW_T));
		std::string flow_template = core::helper::NameDecoder::decodeTemplateName(typeid(FLOW_T));
		if(flow_template.size()) flow_name += "<" + flow_template + ">";

		return getFactory()->m_flowToSofaConversionMap[flow_name];
    }


    const std::map<std::string,std::vector<std::string> > & getsofaToFlowConversionKeys() const
    {
        return m_sofaToFlowConversionMap;
    }

    static SofaDataFactory * getFactory();
private:

    std::map<sofaFactoryKey, std::shared_ptr<BaseCreator> > m_creators;
    std::vector<sofaFactoryKey > m_keys;
    std::map<std::string,std::vector<std::string > > m_flowToSofaConversionMap;
    std::map<std::string,std::vector<std::string> > m_sofaToFlowConversionMap;

    SofaDataFactory() {
//        m_keys.push_back("");
    }
};

}
