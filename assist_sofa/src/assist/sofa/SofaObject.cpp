#include <assist/sofa/SofaObject.h>
#include <assist/sofa/SofaFactory.h>

namespace assist::sofaplugin {

SofaObject::SPtr SofaObject::createSofaObject(core::helper::TreeElement::SPtr node) {
    assist::core::BaseObjectDescription arg;
    arg.className = node->Value();
    node->getAttribute("template",arg.templateName);
    node->getAttribute("namespace",arg.namespaceName);

    core::ClassEntry::SPtr entry = SofaFactory::getInstance()->getEntry(&arg);
    if (entry == NULL) {
        std::cerr << "Error cannot create object with type " << arg.className << std::endl;
        return NULL;
    }


    core::BaseNode::SPtr obj = SofaFactory::create(entry);
    if (obj == NULL) {
        std::cerr << "Error cannot create object with type " << arg.className << std::endl;
        return NULL;
    }

    sofaplugin::SofaObject::SPtr sofa = std::dynamic_pointer_cast<sofaplugin::SofaObject>(obj);
    if (sofa == NULL) {
        std::cerr << "Error cannot create object with type " << arg.className << std::endl;
        return NULL;
    }

    if (node->Attribute("id")) {
        size_t id;
        std::stringstream ss(node->Attribute("id"));
        ss>>id;
        sofa->setId(id);
    }

    sofa->load_object(node);
std::cout << "SOFA " << sofa->getName() << " CREATED" << std::endl;
    return sofa;
}

}
