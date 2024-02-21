#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaNode.h>
#include <assist/sofaplugin/SofaObject.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>
#include <sofa/core/ObjectFactory.h>


namespace assist::sofaplugin {

SofaFactory * SofaFactory::getInstance() {
    static SofaFactory s_sofa_factory;

    return &s_sofa_factory;
}

static void ReleaseLinkDestroy(SofaObject* l) {}

std::shared_ptr<SofaObject> SofaFactory::createSofaObject(sofa::core::objectmodel::BaseObject::SPtr obj,bool ref) {

//    std::cout << "TYPE = " << assist::core::helper::NameDecoder::decodeFullClassName(typeid(*obj)) << std::endl;
//    std::cout << "REG T : " << std::endl;
//    for (auto it=m_sofaobject_factory.cbegin();it!=m_sofaobject_factory.cend();it++) {
//        std::cout << assist::core::helper::NameDecoder::decodeFullClassName(*it->first) << std::endl;
//    }

    if (auto assist = dynamic_cast<sofaplugin::SofaObject*>(obj.get())) {
        return SofaObject::SPtr(assist,ReleaseLinkDestroy);
    }

    auto it = m_sofaobject_factory.find(&typeid(*obj));
    if (it != m_sofaobject_factory.cend()) return it->second(obj.get(),ref);
    return SofaObject::SPtr(new SofaObject(obj.get(),ref));
}

SofaEntry::SofaEntry(const std::string & c, const std::string & t, sofa::core::ObjectFactory::Creator::SPtr creator)
: core::ClassEntry(c,
                   core::helper::NameDecoder::decodeNamespaceName(creator->type()),
                   t)
, m_sofa_creator(creator) {}

core::BaseNode::SPtr SofaEntry::create() {
    sofa::core::objectmodel::BaseObjectDescription arg;
    arg.setAttribute("type",_className);
    arg.setAttribute("template",_templateName);

    sofa::core::objectmodel::BaseContext * ctx = NULL;//sofa::core::objectmodel::BaseContext::getDefault();
    sofa::core::objectmodel::BaseObject::SPtr obj = m_sofa_creator->createInstance(ctx,&arg);
    if (! obj) return NULL;
    obj->setName(getDefaultName());

    return SofaFactory::getInstance()->createSofaObject(obj,true);
}

SofaEntrySofaObject::SofaEntrySofaObject(sofa::core::objectmodel::BaseObject::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaObject::create() {
    return SofaFactory::getInstance()->createSofaObject(m_sofa,true);
}

SofaEntrySofaObjectFromSofa::SofaEntrySofaObjectFromSofa(sofa::core::objectmodel::BaseObject::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaObjectFromSofa::create() {
    return SofaFactory::getInstance()->createSofaObject(m_sofa, false);
}

SofaEntrySofaNode::SofaEntrySofaNode(sofa::simulation::Node::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaNode::create() {
    core::BaseNode::SPtr res(new SofaNode(m_sofa.get(), true));
    return res;
}

SofaEntrySofaNodeFromSofa::SofaEntrySofaNodeFromSofa(sofa::simulation::Node::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaNodeFromSofa::create() {
    core::BaseNode::SPtr res(new SofaNode(m_sofa.get(), false));
    return res;
}

int sofa_factory = core::ObjectFactory::register_factory<SofaFactory>(SofaFactory::getInstance());

}
