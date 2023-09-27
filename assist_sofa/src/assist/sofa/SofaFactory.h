#pragma once

#include <string>
#include <vector>
#include <iostream>

#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/ObjectFactory.h>

#include <assist/sofa/SofaObject.h>
#include <assist/sofa/SofaNode.h>


namespace assist::sofaplugin {

class SofaEntry : public core::ClassEntry {
public:

    SofaEntry(const std::string & c, const std::string & t, sofa::core::ObjectFactory::Creator::SPtr creator)
    : core::ClassEntry(c,
                       core::helper::NameDecoder::decodeNamespaceName(creator->type()),
                       t)
    , m_sofa_creator(creator) {}

    virtual core::BaseNode::SPtr create() {
        sofa::core::objectmodel::BaseObjectDescription arg;
        arg.setAttribute("type",_className);
        arg.setAttribute("template",_templateName);

        sofa::core::objectmodel::BaseContext * ctx = NULL;//sofa::core::objectmodel::BaseContext::getDefault();
        sofa::core::objectmodel::BaseObject::SPtr obj = m_sofa_creator->createInstance(ctx,&arg);
        if (! obj) return NULL;
        obj->setName(getDefaultName());

        core::BaseNode::SPtr res(new SofaObject(obj));
//        res->setName(getDefaultName());
        return res;
    }

private:
    sofa::core::ObjectFactory::Creator::SPtr m_sofa_creator;
};

class SofaEntrySofaObject : public core::ClassEntry {
public:
    SofaEntrySofaObject(sofa::core::objectmodel::BaseObject::SPtr s)
    : core::ClassEntry(s->getClassName(),
                       s->getNameSpaceName(),
                       s->getTemplateName())
    , m_sofa(s) {}

    core::BaseNode::SPtr create() override {
        core::BaseNode::SPtr res(new SofaObject(m_sofa,true));
//        res->setName(m_sofa->getName());
        return res;
    }

private:
    sofa::core::objectmodel::BaseObject::SPtr m_sofa;
};

class SofaEntrySofaNode : public core::ClassEntry {
public:
    SofaEntrySofaNode(sofa::simulation::Node::SPtr s)
    : core::ClassEntry(s->getClassName(),
                       s->getNameSpaceName(),
                       s->getTemplateName())
    , m_sofa(s) {}

    virtual core::BaseNode::SPtr create() {
        core::BaseNode::SPtr res(new SofaNode(m_sofa,true));
//        res->setName(m_sofa->getName());
        return res;
    }

private:
    sofa::simulation::Node::SPtr m_sofa;
};

class SofaFactoryIterator : public core::FactoryIterator {
public:

    SofaFactoryIterator(const std::vector<core::ClassEntry::SPtr> & entries)
    : m_entries(entries) { m_iterator = entries.cbegin(); }

    core::ClassEntry::SPtr get() { return *m_iterator; }

    void next() { m_iterator++; }

    bool end() { return m_iterator==m_entries.cend(); }

private:
    const std::vector<core::ClassEntry::SPtr> & m_entries;
    std::vector<core::ClassEntry::SPtr>::const_iterator m_iterator;
};

class SofaFactory : public core::ObjectFactory {
    friend class RegisterObject;
    friend class ObjectFactory;
public:

    typedef std::map<std::string, std::map<std::string, core::ClassEntry::SPtr> > EntryMap;

    void register_entry(core::ClassEntry::SPtr ) override {
//        m_entries.insert(entry);
        std::cerr << "CANNOT REGISTER CLASS TO SOFA" << std::endl;
    }

    const std::string getName() const override { return "Sofa"; }

    core::FactoryIterator::SPtr iterator() const override {
        update_sofa_entries();
        return core::FactoryIterator::SPtr(new SofaFactoryIterator(m_entries));
    }

    virtual bool hasTask() const override { return true; }

    virtual bool hasData() const override { return false; }

    void update_sofa_entries() const {
        std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> sofa_entries;
        sofa::core::ObjectFactory::getInstance()->getAllEntries(sofa_entries);

        m_entries.clear();
        for (unsigned i=0;i<sofa_entries.size();i++) {
            sofa::core::ObjectFactory::ClassEntry::SPtr e = sofa_entries[i];

            for (auto it=e->creatorMap.cbegin();it!=e->creatorMap.cend();it++) {
               sofa::core::ObjectFactory::Creator::SPtr creator = it->second;

               m_entries.push_back(core::ClassEntry::SPtr(new SofaEntry(e->className,it->first,creator)));
            }
        }
    }

    static SofaFactory * getInstance();

private:
    SofaFactory() {}

    mutable std::vector<core::ClassEntry::SPtr> m_entries;
};

}
