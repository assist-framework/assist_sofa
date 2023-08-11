#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/ObjectFactory.h>
#include <sofa/core/ObjectFactory.h>
#include <assist/sofa/task/SofaObject.h>

namespace assist::sofaplugin {

class SofaEntry : public core::ClassEntry {
public:

    SofaEntry(sofa::core::ObjectFactory::ClassEntry::SPtr e)
    : core::ClassEntry(e->className,"sofa",e->defaultTemplate)
    , m_sofa_entry(e) {}

    virtual core::BaseNode::SPtr create() {

        sofa::core::objectmodel::BaseObject::SPtr obj;
        for (auto it=m_sofa_entry->creatorMap.cbegin();it!=m_sofa_entry->creatorMap.cend();it++) {
//            if (it->first == _templateName) {
                sofa::core::ObjectFactory::Creator::SPtr creator = it->second;

                sofa::core::objectmodel::BaseObjectDescription arg;
                arg.setAttribute("type",_className);
                arg.setAttribute("template",_templateName);

                sofa::core::objectmodel::BaseContext * ctx = NULL;//sofa::core::objectmodel::BaseContext::getDefault();
                sofa::core::objectmodel::BaseObject::SPtr obj = creator->createInstance(ctx,&arg);

                if (obj) {
                    return core::BaseNode::SPtr(new SofaObject(obj));
                }
//            }
        }

        return NULL;
    }

private:
    sofa::core::ObjectFactory::ClassEntry::SPtr m_sofa_entry;
};

class SofaFactoryIterator : public core::FactoryIterator {
public:

    SofaFactoryIterator() {
        sofa::core::ObjectFactory::getInstance()->getAllEntries(m_entries);
        m_iterator = m_entries.begin();
    }

    core::ClassEntry::SPtr get() {
        return core::ClassEntry::SPtr(new SofaEntry(*m_iterator));
    }

    void next() { m_iterator++; }

    bool end() { return m_iterator==m_entries.cend(); }

private:
    std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> m_entries;
    std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr>::const_iterator m_iterator;
};

class SofaFactory : public core::ObjectFactory {
    friend class RegisterObject;
    friend class ObjectFactory;
private:

    typedef std::map<std::string, std::map<std::string, core::ClassEntry::SPtr> > EntryMap;

    void register_entry(core::ClassEntry::SPtr ) override {
//        m_entries.insert(entry);
        std::cerr << "CANNOT REGISTER CLASS TO SOFA" << std::endl;
    }

    const std::string getName() const override { return "Sofa"; }

    core::FactoryIterator::SPtr iterator() const override {
        return core::FactoryIterator::SPtr(new SofaFactoryIterator());
    }

    virtual bool hasTask() const override { return true; }

    virtual bool hasData() const override { return false; }

private:
    SofaFactory() {}

};

}
