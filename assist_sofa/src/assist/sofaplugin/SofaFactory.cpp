#include <assist/sofaplugin/SofaFactory.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>

namespace assist::sofaplugin {


SofaEntry::SofaEntry(sofa::core::ObjectFactory::Creator::SPtr creator, const std::string &c, const std::string &t)
: m_sofa_creator(creator)
, m_className(c)
, m_templateName(t){}

void SofaEntry::create(sofa::core::objectmodel::BaseContext * ctx) {
    sofa::core::objectmodel::BaseObjectDescription arg;
    arg.setAttribute("type",m_className);
    arg.setAttribute("template",m_templateName);
    if (arg.getAttributeMap().find("name") == arg.getAttributeMap().cend()) {
        arg.setAttribute("name", m_className);
    }

    sofa::core::objectmodel::BaseObject::SPtr obj = m_sofa_creator->createInstance(ctx,&arg);
//     // if (obj) {
//     //     ctx->addObject(obj);
//     //     return NULL;
//     // }

//     return NULL;
//     // return SofaFactory::getInstance()->createSofaObject(obj);
}

}
