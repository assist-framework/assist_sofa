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

static void ReleaseLinkDestroy(SofaObject* ) {}

std::shared_ptr<SofaObject> SofaFactory::createSofaObject(sofa::core::objectmodel::BaseObject::SPtr obj) {

//    std::cout << "TYPE = " << assist::core::helper::NameDecoder::decodeFullClassName(typeid(*obj)) << std::endl;
//    std::cout << "REG T : " << std::endl;
//    for (auto it=m_sofaobject_factory.cbegin();it!=m_sofaobject_factory.cend();it++) {
//        std::cout << assist::core::helper::NameDecoder::decodeFullClassName(*it->first) << std::endl;
//    }

    if (auto assist = dynamic_cast<sofaplugin::SofaObject*>(obj.get())) {
        SofaObject::SPtr sofaObject(assist,ReleaseLinkDestroy);
        sofaObject->addInput(&sofaObject->getSofaObject()->name);
        return sofaObject;
    }

    auto it = m_sofaobject_factory.find(&typeid(*obj));
    if (it != m_sofaobject_factory.cend()) return it->second(obj.get());

    SofaObject::SPtr sofaObject(new SofaObject(obj.get()));
    sofaObject->addInput(&sofaObject->getSofaObject()->name);
    return sofaObject;
}

SofaEntry::SofaEntry(const std::string & c, const std::string & t, sofa::core::ObjectFactory::Creator::SPtr creator)
: core::ClassEntry(c,
                   core::helper::NameDecoder::decodeNamespaceName(creator->type()),
                   t)
, m_sofa_creator(creator) {}

const std::type_info & SofaEntry::getType() {
    //should replace by the typeid of the sofaentry
    return m_sofa_creator->type();
}

core::BaseNode::SPtr SofaEntry::create() {
    sofa::core::objectmodel::BaseObjectDescription arg;
    arg.setAttribute("type",_className);
    arg.setAttribute("template",_templateName);
    if (arg.getAttributeMap().find("name") == arg.getAttributeMap().cend()) {
        arg.setAttribute("name", _className + std::to_string(assist::core::BaseNode::getNbCreatedNodes()));
    }

    sofa::core::objectmodel::BaseContext * ctx = NULL;//sofa::core::objectmodel::BaseContext::getDefault();
    sofa::core::objectmodel::BaseObject::SPtr obj = m_sofa_creator->createInstance(ctx,&arg);
    if (! obj) return NULL;

    return SofaFactory::getInstance()->createSofaObject(obj);
}

SofaEntrySofaObject::SofaEntrySofaObject(sofa::core::objectmodel::BaseObject::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

const std::type_info & SofaEntrySofaObject::getType() {
        return typeid(m_sofa.get());
}


core::BaseNode::SPtr SofaEntrySofaObject::create() {
    return SofaFactory::getInstance()->createSofaObject(m_sofa);
}

SofaEntrySofaObjectFromSofa::SofaEntrySofaObjectFromSofa(sofa::core::objectmodel::BaseObject::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}


const std::type_info & SofaEntrySofaObjectFromSofa::getType() {
    return typeid(m_sofa.get());
}

core::BaseNode::SPtr SofaEntrySofaObjectFromSofa::create() {
    return SofaFactory::getInstance()->createSofaObject(m_sofa);
}


const std::type_info & SofaEntrySofaNode::getType() {
    return typeid(m_sofa.get());
}

SofaEntrySofaNode::SofaEntrySofaNode(sofa::simulation::Node::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaNode::create() {
    SofaNode::SPtr res(new SofaNode(m_sofa.get()));
    return res;
}

SofaEntrySofaNodeFromSofa::SofaEntrySofaNodeFromSofa(sofa::simulation::Node::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

const std::type_info & SofaEntrySofaNodeFromSofa::getType() {
    return typeid(m_sofa.get());
}

core::BaseNode::SPtr SofaEntrySofaNodeFromSofa::create() {
    SofaNode::SPtr res(new SofaNode(m_sofa.get()));
    return res;
}

int sofa_factory = core::ObjectFactory::register_factory<SofaFactory>(SofaFactory::getInstance());

}
