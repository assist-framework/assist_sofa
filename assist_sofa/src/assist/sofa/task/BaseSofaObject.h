#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/vector.h>
#include <tinyxml/tinyxml.h>
#include <sofa/simulation/common/xml/XML.h>
#include <sofa/simulation/common/xml/BaseElement.h>
#include <sofa/helper/system/PluginManager.h>


namespace assist::sofaplugin
{


class SofaDataWrapper
{
public:
    SofaDataWrapper() : m_object(NULL) {}

    friend std::istream& operator >> ( std::istream& in, SofaDataWrapper & d)
    {
        std::string key0;
        std::string key1;
        std::string key2;

        while(std::getline(in,key0,'|') && std::getline(in,key1,'|') && std::getline(in,key2,'|'))
        {
            d.m_conversionsKeys[key0] = std::make_pair(key1,key2);
        }

        return in;
    }

    friend std::ostream& operator << ( std::ostream& out, const SofaDataWrapper & d)
    {
        for(auto key :  d.m_conversionsKeys)
        {
            out << key.first << "|" << key.second.first<< "|"<< key.second.second<<"|";
        }
        return out;
    }

    void addDataExposition(std::string dataName, sofaFactoryKey conversionKey)
    {
        m_conversionsKeys[dataName] = conversionKey;
    }

    bool isExternalized(std::string i) const
    {
        return m_conversionsKeys.find(i) != m_conversionsKeys.end();
    }

    void delIndex(std::string i)
    {
        m_conversionsKeys.erase(i);
    }

    void clear()
    {
        m_conversionsKeys.clear();
    }

    void setSofaObject(sofa::core::objectmodel::BaseObject * object)
    {
        m_object = object;
    }

    sofa::core::objectmodel::BaseObject * getSofaObject()
    {
        return m_object;
    }

    std::map<std::string,sofaFactoryKey> m_conversionsKeys;
    sofa::core::objectmodel::BaseObject* m_object;
};

class BaseSofaObject : public core::TaskNode
{
public:

	Params<SofaDataWrapper> p_in_data;
	Params<SofaDataWrapper> p_out_data;


	BaseSofaObject()
	: p_in_data(initParams(&p_in_data,"in_data","template of sofa object to create"))
    , p_out_data(initParams(&p_out_data,"out_data","template of sofa object to create"))
	{
        p_in_data.addCallback([this]() { updateInputs(); });
        p_out_data.addCallback([this](){ updateOutputs();});
	}

    virtual ~BaseSofaObject() = default;


    bool updateInputs()
    {

//        if(!p_in_data.getValue().m_object)
//            return false;

        //Update
        std::set<DataSofa::SPtr> deleteLink;
        std::set<std::string> currentLinks;

        for(auto sofaData : m_in_data)
        {
            if(!p_in_data.getValue().isExternalized(sofaData->getFlowDataName().substr(3)))
                deleteLink.insert(sofaData);
            else
                currentLinks.insert(sofaData->getFlowDataName().substr(3));
        }
        for(auto sofaData : deleteLink)
        {
			m_in_data.erase(sofaData);
        }

        //Add new
        for(auto link : p_in_data.beginEdit().m_conversionsKeys)
        {
            if(currentLinks.find(link.first) == currentLinks.end())
            {
				DataSofa::SPtr data = SofaDataFactory::createToSofaData(link.second,this,"in_"+link.first);
                if(data)
                {
					m_in_data.insert(data);
				}
                else
                {
                    return false;
                }
            }
        }
		if(p_in_data.getValue().m_object)
		{
			for( auto sofaData : m_in_data)
			{
				sofaData->setData(p_in_data.getValue().m_object->findData(sofaData->getFlowDataName().substr(3)));
			}
		}


        return true;
    }

    bool updateOutputs()
    {

        //Update
        std::set<DataSofa::SPtr> deleteLink;
        std::set<std::string> currentLinks;
        for(auto sofaData : m_out_data)
        {
            if(!p_out_data.getValue().isExternalized(sofaData->getFlowDataName().substr(4)))
                deleteLink.insert(sofaData);
            else
                currentLinks.insert(sofaData->getFlowDataName().substr(4));
        }
        for(auto sofaData : deleteLink)
        {
            m_out_data.erase(sofaData);
        }

        //Add new
        for(auto link : p_out_data.beginEdit().m_conversionsKeys)
        {
            if(currentLinks.find(link.first) == currentLinks.end())
            {
				DataSofa::SPtr data = SofaDataFactory::createFromSofaData(link.second,this,"out_"+link.first);
                if(data)
                {
                    m_out_data.insert(data);
                }
                else
                {
                    return false;
                }
            }
        }

		if(p_out_data.getValue().m_object)
		{
			for( auto sofaData : m_out_data)
			{
				sofaData->setData(p_out_data.getValue().m_object->findData(sofaData->getFlowDataName().substr(4)));
			}
		}


		return true;

    }


    void setObjectExternalization(sofa::core::objectmodel::BaseObject * object)
    {
        p_in_data.beginEdit().setSofaObject(object);
        p_out_data.beginEdit().setSofaObject(object);
        p_in_data.endEdit();
        p_out_data.endEdit();
    }

    void clearExternalization()
    {
        p_in_data.beginEdit().clear();
        p_out_data.beginEdit().clear();
        p_in_data.endEdit();
        p_out_data.endEdit();
    }




protected:


	std::set<DataSofa::SPtr> m_in_data;
	std::set<DataSofa::SPtr> m_out_data;

};

}