#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <functional>

#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/ObjectFactory.h>

#include <sofa/simulation/Node.h>
#include <sofa/core/objectmodel/BaseComponent.h>

namespace assist::sofaplugin {

class SofaRoot;
class AssistSofaObjectWrapper;
class AssistSofaNodeWrapper;
class AssistSofaParamsWrapper;

class SofaEntry {
public:
    SofaEntry(sofa::core::ObjectFactory::Creator::SPtr creator,const std::string & c,const std::string & t);

    virtual ~SofaEntry() {}

    virtual void create(sofa::core::objectmodel::BaseContext * ctx);

    std::string getNamespaceName() { return core::helper::NameDecoder::decodeNamespaceName(m_sofa_creator->type()); }

    std::string getClassName() { return m_className; }

    std::string getTemplateName() { return m_templateName; }


private:
    sofa::core::ObjectFactory::Creator::SPtr m_sofa_creator;
    std::string m_className;
    std::string m_templateName;

};

class SofaFactoryIterator : public core::FactoryIterator<SofaEntry> {
public:

    SofaFactoryIterator(const std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> & sofa_entries)
    : m_sofa_entries(sofa_entries) {
        m_entry_id = 0;
        if (m_entry_id < m_sofa_entries.size())
            m_iterator = m_sofa_entries[m_entry_id]->creatorMap.cbegin();
    }

    virtual ~SofaFactoryIterator() {}

    void next() override {
        m_iterator++;

        if (m_iterator == m_sofa_entries[m_entry_id]->creatorMap.cend()) {
            m_entry_id++;
            if (m_entry_id < m_sofa_entries.size())
                m_iterator = m_sofa_entries[m_entry_id]->creatorMap.cbegin();
        }
    }

    bool end() override {
        return m_entry_id>=m_sofa_entries.size();
    }

    std::shared_ptr<SofaEntry> getEntry() override {
        return std::shared_ptr<SofaEntry>(new SofaEntry(m_iterator->second,
                                                        m_sofa_entries[m_entry_id]->className,
                                                        core::helper::NameDecoder::decodeTemplateName(m_iterator->second->type())));
    }

private:
    const std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> & m_sofa_entries;
    unsigned m_entry_id;
    std::map<std::string, sofa::core::ObjectFactory::Creator::SPtr>::const_iterator m_iterator;
};

AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject * obj);
inline AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject::SPtr obj) { return toAssistObject(obj.get()); }

AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node * obj);
inline AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node::SPtr obj) { return toAssistNode(obj.get()); }

AssistSofaParamsWrapper * toAssistData(sofa::core::objectmodel::BaseData * data);


}
