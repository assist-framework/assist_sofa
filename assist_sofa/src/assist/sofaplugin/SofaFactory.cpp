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

    core::BaseNode::SPtr res(new SofaObject(obj));
//        res->setName(getDefaultName());
    return res;
}

SofaEntrySofaObject::SofaEntrySofaObject(sofa::core::objectmodel::BaseObject::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaObject::create() {
    core::BaseNode::SPtr res(new SofaObject(m_sofa));
    return res;
}

SofaEntrySofaObjectFromSofa::SofaEntrySofaObjectFromSofa(sofa::core::objectmodel::BaseObject * s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaObjectFromSofa::create() {
    core::BaseNode::SPtr res(new SofaObject(m_sofa));
    return res;
}

SofaEntrySofaNode::SofaEntrySofaNode(sofa::simulation::Node::SPtr s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaNode::create() {
//    sofa::core::objectmodel::BaseObjectDescription desc;
//    auto obj = sofa::simulation::graph::DAGNode::create(NULL,&desc);

    core::BaseNode::SPtr res(new SofaNode(m_sofa));
//        res->setName(m_sofa->getName());
    return res;
}

SofaEntrySofaNodeFromSofa::SofaEntrySofaNodeFromSofa(sofa::simulation::Node * s)
: core::ClassEntry(s->getClassName(),s->getNameSpaceName(),s->getTemplateName())
, m_sofa(s) {}

core::BaseNode::SPtr SofaEntrySofaNodeFromSofa::create() {
    core::BaseNode::SPtr res(new SofaNode(m_sofa));
//        res->setName(m_sofa->getName());
    return res;
}

int sofa_factory = core::ObjectFactory::register_factory<SofaFactory>(SofaFactory::getInstance());

}
