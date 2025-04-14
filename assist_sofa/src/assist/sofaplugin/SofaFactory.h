#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <functional>

#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <assist/sofaplugin/AssistSofaContext.h>

namespace assist::sofaplugin {

class SofaObject;
class SofaNode;

class SofaEntry {
public:
    SofaEntry(sofa::core::ObjectFactory::Creator::SPtr creator,const std::string & c,const std::string & t);
    virtual void create(sofa::core::objectmodel::BaseContext * ctx);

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

    std::string getClassName() override {
        return m_sofa_entries[m_entry_id]->className;
    }

    std::string getNamespace() override {
        return core::helper::NameDecoder::decodeNamespaceName(m_iterator->second->type());
    }

    std::string getTemplate() override {
        return m_iterator->first;
    }

    void next() {
        m_iterator++;

        if (m_iterator == m_sofa_entries[m_entry_id]->creatorMap.cend()) {
            m_entry_id++;
            if (m_entry_id < m_sofa_entries.size())
                m_iterator = m_sofa_entries[m_entry_id]->creatorMap.cbegin();
        }
    }

    bool end() {
        return m_entry_id>=m_sofa_entries.size();
    }

    std::shared_ptr<SofaEntry> getCreator() {
        return std::shared_ptr<SofaEntry>(new SofaEntry(m_iterator->second,getClassName(),getTemplate()));
    }

private:
    const std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> & m_sofa_entries;
    unsigned m_entry_id;
    std::map<std::string, sofa::core::ObjectFactory::Creator::SPtr>::const_iterator m_iterator;
};

class SofaAssistWrapperCreator {
public:
    typedef std::shared_ptr<SofaAssistWrapperCreator> SPtr;

    virtual std::string getName() const = 0;

    virtual BaseSofaObjectWrapper::SPtr create(sofa::core::objectmodel::BaseObject * obj) const = 0;

};

template<class SOFA_T,class ASSIST_T>
class TSofaAssistWrapperCreator : public SofaAssistWrapperCreator {
public:

    std::string getName() const override {
        return core::helper::NameDecoder::decodeClassName(typeid(ASSIST_T));
    }

    BaseSofaObjectWrapper::SPtr create(sofa::core::objectmodel::BaseObject * obj) const override {
        return BaseSofaObjectWrapper::SPtr(new ASSIST_T(obj));
    }

};

class SofaFactory {
// class SofaFactory : public core::ObjectFactory {
//     friend class RegisterObject;
//     friend class ObjectFactory;
public:


    static const std::set<SofaAssistWrapperCreator::SPtr> & getWrapper(sofa::core::objectmodel::BaseObject * o) {
        static std::set<SofaAssistWrapperCreator::SPtr> s_empty_wrappers;

        auto it = getInstance()->m_assist_wrappers.find(&typeid(*o));

        if (it == getInstance()->m_assist_wrappers.cend()) return s_empty_wrappers;
        return it->second;
    }

//     typedef std::function<std::shared_ptr<SofaObject>(sofa::core::objectmodel::BaseObject*) > CreateFunc;
//     typedef std::map<std::string, std::map<std::string, core::ClassEntry::SPtr> > EntryMap;

//     void register_entry(core::ClassEntry::SPtr ) override {
// //        m_entries.insert(entry);
//         std::cerr << "CANNOT REGISTER CLASS TO SOFA" << std::endl;
//     }

//     const std::string getName() const override { return "Sofa"; }

//     core::FactoryIterator::SPtr iterator() const override {
//         update_sofa_entries();
//         return core::FactoryIterator::SPtr(new SofaFactoryIterator(m_entries));
//     }

//     void update_sofa_entries() const {
//         std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> sofa_entries;
//         sofa::core::ObjectFactory::getInstance()->getAllEntries(sofa_entries);

//         m_entries.clear();

//         for (unsigned i=0;i<m_assist_entries.size();i++) {
//             m_entries.push_back(m_assist_entries[i]);
//         }

//         for (unsigned i=0;i<sofa_entries.size();i++) {
//             sofa::core::ObjectFactory::ClassEntry::SPtr e = sofa_entries[i];

//             for (auto it=e->creatorMap.cbegin();it!=e->creatorMap.cend();it++) {
//                sofa::core::ObjectFactory::Creator::SPtr creator = it->second;

//                m_entries.push_back(core::ClassEntry::SPtr(new SofaEntry(e->className,it->first,creator,e->description.c_str())));
//             }
//         }
//     }

     static SofaFactory * getInstance();

//     // /**
//     //  * @brief Creates an Assist object from a given SOFA object.
//     //  *
//     //  * This function checks if an Assist type is associated with the provided
//     //  * SOFA type (BaseObject). If an associated type exists, it creates the
//     //  * corresponding Assist object, which may have specific signals or behaviors
//     //  * based on the type of the SOFA object. If no associated type is found,
//     //  * a default SofaObject is created.
//     //  *
//     //  * @param sofaObject A smart pointer to the SOFA object of type BaseObject.
//     //  * @return A shared pointer to the corresponding Assist object or default SofaObject.
//     //  */
//     // std::shared_ptr<SofaObject> createSofaObject(sofa::core::objectmodel::BaseObject::SPtr sofaObject);


//     // /**
//     //  * @brief Creates an Assist node from a given SOFA node.
//     //  *
//     //  * This function checks if an Assist type is associated with the provided
//     //  * SOFA type (Node). If an associated type exists, it creates the
//     //  * corresponding Assist node, which may have specific signals or behaviors
//     //  * depending on the type of the SOFA node. If no associated type is found,
//     //  * a default SofaNode is created.
//     //  *
//     //  * @param sofaNode A smart pointer to the SOFA node of type Node.
//     //  * @return A shared pointer to the corresponding Assist node or default SofaNode.
//     //  */
//     // std::shared_ptr<SofaNode> createSofaNode(sofa::simulation::Node::SPtr sofaNode);

    class RegisterClass {
    public:

        // template<class SOFA_T,class ASSIST_T>
        // static std::shared_ptr<SofaObject> create_sofa_factory(sofa::core::objectmodel::BaseObject* sofa) {
        //     SOFA_T* sofa_t = dynamic_cast<SOFA_T*>(sofa);
        //     if (sofa_t==NULL) return NULL;
        //     return std::shared_ptr<ASSIST_T>(new ASSIST_T(sofa_t));
        // }

        template<class ASSIST_T>
        RegisterClass add_sofa() {
            getInstance()->m_assist_wrappers[&typeid(typename ASSIST_T::SOFA_TYPE)].insert(SofaAssistWrapperCreator::SPtr(new TSofaAssistWrapperCreator<typename ASSIST_T::SOFA_TYPE,ASSIST_T>()));
            return *this;
        }

//         template<class ASSIST_T>
//         RegisterClass add_sofa(const char * d) {
//             core::ClassEntry::SPtr entry(new core::NodeClassEntry<ASSIST_T>(d));
//             getInstance()->m_assist_entries.push_back(entry);
//             return *this;
//         }

//         template<class ASSIST_T>
//         RegisterClass add_data(const char * d) {
//             core::ClassEntry::SPtr entry(new core::DataClassEntry<ASSIST_T >(d));
//             getInstance()->m_assist_entries.push_back(entry);
//             return *this;
//         }

        operator int() { return 0; }
    };


 private:
    std::map<const std::type_info *,std::set<SofaAssistWrapperCreator::SPtr> > m_assist_wrappers;

    SofaFactory() {}

//     mutable std::vector<core::ClassEntry::SPtr> m_entries;

//     //factory to create specific SofaObjects (assist) from a Sofa (Base) Object
//     // std::map<const std::type_info *,CreateFunc> m_sofaobject_factory;
//     std::vector<core::ClassEntry::SPtr> m_assist_entries;


};

}
