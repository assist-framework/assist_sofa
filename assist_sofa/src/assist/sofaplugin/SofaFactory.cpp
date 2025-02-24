#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaNode.h>
#include <assist/sofaplugin/SofaObject.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>
#include <sofa/core/ObjectFactory.h>


namespace assist::sofaplugin {

// SofaFactory * SofaFactory::getInstance() {
//     static SofaFactory s_sofa_factory;

//     return &s_sofa_factory;
// }

// static void ReleaseLinkDestroy(SofaObject* ) {}

// std::shared_ptr<SofaNode> SofaFactory::createSofaNode(sofa::simulation::Node::SPtr sofa) {
//     SofaNode::SPtr sofaNode(new SofaNode(sofa.get()));
//     setup(sofaNode);
//     return sofaNode;
// }

// std::shared_ptr<SofaObject> SofaFactory::createSofaObject(sofa::core::objectmodel::BaseObject::SPtr obj) {

// //    std::cout << "TYPE = " << assist::core::helper::NameDecoder::decodeFullClassName(typeid(*obj)) << std::endl;
// //    std::cout << "REG T : " << std::endl;
// //    for (auto it=m_sofaobject_factory.cbegin();it!=m_sofaobject_factory.cend();it++) {
// //        std::cout << assist::core::helper::NameDecoder::decodeFullClassName(*it->first) << std::endl;
// //    }

//     if (auto assist = dynamic_cast<sofaplugin::SofaObject*>(obj.get())) {
//         SofaObject::SPtr sofaObject(assist,ReleaseLinkDestroy);
//         sofaObject->addInput(&sofaObject->getSofaObject()->name);
//         setup(sofaObject);
//         return sofaObject;
//     }

//     auto it = m_sofaobject_factory.find(&typeid(*obj));
//     if (it != m_sofaobject_factory.cend()) {
//         SofaObject::SPtr sofaObject= it->second(obj.get());
//         setup(sofaObject);
//         return sofaObject;
//     }

//     SofaObject::SPtr sofaObject(new SofaObject(obj.get()));
//     sofaObject->addInput(&sofaObject->getSofaObject()->name);
//     setup(sofaObject);
//     return sofaObject;
// }

SofaEntry::SofaEntry(sofa::core::ObjectFactory::Creator::SPtr creator, const std::string &c, const std::string &t)
: m_sofa_creator(creator)
, m_className(c)
, m_templateName(t){}

// const std::type_info & SofaEntry::getType() {
//     //should replace by the typeid of the sofaentry
//     return m_sofa_creator->type();
// }

void SofaEntry::create(sofa::core::objectmodel::BaseContext * ctx) {
    sofa::core::objectmodel::BaseObjectDescription arg;
    arg.setAttribute("type",m_className);
    arg.setAttribute("template",m_templateName);
    if (arg.getAttributeMap().find("name") == arg.getAttributeMap().cend()) {
        arg.setAttribute("name", m_className);
    }

//     sofa::core::objectmodel::BaseContext * ctx = NULL;//sofa::core::objectmodel::BaseContext::getDefault();
    sofa::core::objectmodel::BaseObject::SPtr obj = m_sofa_creator->createInstance(ctx,&arg);
//     // if (obj) {
//     //     ctx->addObject(obj);
//     //     return NULL;
//     // }

//     return NULL;
//     // return SofaFactory::getInstance()->createSofaObject(obj);
}

// int sofa_factory = core::ObjectFactory::register_factory<SofaFactory>(SofaFactory::getInstance());

}
