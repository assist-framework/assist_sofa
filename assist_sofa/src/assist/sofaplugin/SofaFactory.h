#pragma once

#include <string>
#include <iostream>

#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/ObjectFactory.h>

#include <sofa/simulation/Node.h>
#include <sofa/core/objectmodel/BaseComponent.h>

#include <assist/sofaplugin/AssistSofaTypes.h>
#include <assist/core/type/VecAccessor.h>

namespace assist::sofaplugin {

class SofaRoot;
class AssistSofaObjectWrapper;
class AssistSofaNodeWrapper;
class AssistSofaParamsWrapper;

void releaseSofaWrappers(sofa::simulation::Node * root);
void releaseSofaObjectWrappers(sofa::core::objectmodel::BaseObject * object);
AssistSofaNodeWrapper * findAssistNode(sofa::simulation::Node * node);
bool isPromotingSofaNode(sofa::simulation::Node * node);
sofa::simulation::Node * promoteSofaNode(sofa::simulation::Node * node, AssistSofaNodeWrapper * wrapper);

class SofaEntry {
public:

    SofaEntry(sofa::core::ObjectFactory::BaseObjectCreator::SPtr creator, const std::string &c, const std::string &t)
    : m_sofa_creator(creator)
    , m_className(c)
    , m_templateName(t){}

    virtual ~SofaEntry() {}

    void create(sofa::core::objectmodel::BaseContext * ctx) {
        sofa::core::objectmodel::BaseObjectDescription arg;
        arg.setAttribute("type",m_className);
        arg.setAttribute("template",m_templateName);
        if (arg.getAttributeMap().find("name") == arg.getAttributeMap().cend()) {
            arg.setAttribute("name", m_className);
        }

        m_sofa_creator->createInstance(ctx,&arg);
    }


    std::string getNamespaceName() { return core::helper::NameDecoder::decodeNamespaceName(m_sofa_creator->type()); }

    std::string getClassName() { return m_className; }

    std::string getTemplateName() { return m_templateName; }

    static Iterable<SofaEntry> getSofaEntries();

private:
    sofa::core::ObjectFactory::BaseObjectCreator::SPtr m_sofa_creator;
    std::string m_className;
    std::string m_templateName;

};

struct SofaWrapperFactoryTag {

    static AssistSofaObjectWrapper * defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        // not found in top-level children
        std::cerr << "[SofaWrapperFactory] : Cannot find handler for type " << core::helper::NameDecoder::decodeFullName(runtime_type) << std::endl;
        return NULL;
    }

    // Factory pour le SAVE de n’importe quel type T
    using Factory = assist::core::TreeFactory<SofaWrapperFactoryTag,               // Tag unique
        AssistSofaObjectWrapper *                   // RETURN
    >;
};


struct SofaReadDataVecTag {

    static std::shared_ptr<core::BaseReadVecAccessor> defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        std::cerr << "[SofaReadDataVec] : Cannot find handler for type " << core::helper::NameDecoder::decodeFullName(runtime_type) << std::endl;
        return NULL;
    }

    // Factory pour le SAVE de n’importe quel type T
    using Factory = assist::core::TreeFactory<SofaReadDataVecTag,               // Tag unique
        std::shared_ptr<core::BaseReadVecAccessor >                   // RETURN
    >;
};


struct SofaWriteDataVecTag {

    static std::shared_ptr<core::BaseWriteVecAccessor> defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        std::cerr << "[SofaWriteDataVec] : Cannot find handler for type " << core::helper::NameDecoder::decodeFullName(runtime_type) << std::endl;
        return NULL;
    }

    // Factory pour le SAVE de n’importe quel type T
    using Factory = assist::core::TreeFactory<SofaWriteDataVecTag,               // Tag unique
        std::shared_ptr<core::BaseWriteVecAccessor >                   // RETURN
    >;
};

using SofaWrapperFactory=SofaWrapperFactoryTag::Factory;

using SofaReadDataVecFactory=SofaReadDataVecTag::Factory;
using SofaWriteDataVecFactory=SofaWriteDataVecTag::Factory;

AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject * obj);
inline AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject::SPtr obj) { return toAssistObject(obj.get()); }

AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node * obj);
inline AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node::SPtr obj) { return toAssistNode(obj.get()); }

AssistSofaParamsWrapper * toAssistData(sofa::core::objectmodel::BaseData * data);


}
