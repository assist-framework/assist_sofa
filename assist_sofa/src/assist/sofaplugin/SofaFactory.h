#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <functional>

#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/Node.h>

namespace assist::sofaplugin {

class SofaObject;
class SofaNode;

class SofaEntry : public core::ClassEntry {
public:
    SofaEntry(const std::string & c, const std::string & t, sofa::core::ObjectFactory::Creator::SPtr creator);
    virtual core::BaseNode::SPtr create();

    const std::type_info & getType();
private:
    sofa::core::ObjectFactory::Creator::SPtr m_sofa_creator;
};

class SofaEntrySofaObject : public core::ClassEntry {
public:
    SofaEntrySofaObject(sofa::core::objectmodel::BaseObject::SPtr s);
    core::BaseNode::SPtr create() override;

    const std::type_info & getType();
private:
    sofa::core::objectmodel::BaseObject::SPtr m_sofa;
};

class SofaEntrySofaObjectFromSofa : public core::ClassEntry {
public:
    SofaEntrySofaObjectFromSofa(sofa::core::objectmodel::BaseObject::SPtr s);
    core::BaseNode::SPtr create() override;

    const std::type_info & getType();
private:
    sofa::core::objectmodel::BaseObject::SPtr m_sofa;
};

class SofaEntrySofaNode : public core::ClassEntry {
public:
    SofaEntrySofaNode(sofa::simulation::Node::SPtr s);
    virtual core::BaseNode::SPtr create() override;

    const std::type_info & getType();
private:
    sofa::simulation::Node::SPtr m_sofa;
};

class SofaEntrySofaNodeFromSofa : public core::ClassEntry {
public:
    SofaEntrySofaNodeFromSofa(sofa::simulation::Node::SPtr s);
    virtual core::BaseNode::SPtr create() override;

    const std::type_info & getType();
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

    typedef std::function<std::shared_ptr<SofaObject>(sofa::core::objectmodel::BaseObject*) > CreateFunc;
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

        for (unsigned i=0;i<m_assist_entries.size();i++) {
            m_entries.push_back(m_assist_entries[i]);
        }

        for (unsigned i=0;i<sofa_entries.size();i++) {
            sofa::core::ObjectFactory::ClassEntry::SPtr e = sofa_entries[i];

            for (auto it=e->creatorMap.cbegin();it!=e->creatorMap.cend();it++) {
               sofa::core::ObjectFactory::Creator::SPtr creator = it->second;

               m_entries.push_back(core::ClassEntry::SPtr(new SofaEntry(e->className,it->first,creator)));
            }
        }
    }

    static SofaFactory * getInstance();

    std::shared_ptr<SofaObject> createSofaObject(sofa::core::objectmodel::BaseObject::SPtr);

    class RegisterClass {
    public:

        template<class SOFA_T,class ASSIST_T>
        static std::shared_ptr<SofaObject> create_sofa_factory(sofa::core::objectmodel::BaseObject* sofa) {
            SOFA_T* sofa_t = dynamic_cast<SOFA_T*>(sofa);
            if (sofa_t==NULL) return NULL;
            return std::shared_ptr<ASSIST_T>(new ASSIST_T(sofa_t));
        }

        template<class SOFA_T,class ASSIST_T>
        RegisterClass add_sofa() {
            getInstance()->m_sofaobject_factory[&typeid(SOFA_T)] = &RegisterClass::create_sofa_factory<SOFA_T,ASSIST_T>;
            return RegisterClass();
        }

        template<class ASSIST_T>
        RegisterClass add_task() {
            core::ClassEntry::SPtr entry(new core::TaskClassEntry<ASSIST_T>());
            getInstance()->m_assist_entries.push_back(entry);
            return *this;
        }

        template<class ASSIST_T>
        RegisterClass add_data() {
            core::ClassEntry::SPtr entry(new core::DataClassEntry<ASSIST_T >());
            getInstance()->m_assist_entries.push_back(entry);
            return *this;
        }

        operator int() { return 0; }
    };


private:
    SofaFactory() {}

    mutable std::vector<core::ClassEntry::SPtr> m_entries;

    //factory to create specific SofaObjects (assist) from a Sofa (Base) Object
    std::map<const std::type_info *,CreateFunc> m_sofaobject_factory;
    std::vector<core::ClassEntry::SPtr> m_assist_entries;
};

}
