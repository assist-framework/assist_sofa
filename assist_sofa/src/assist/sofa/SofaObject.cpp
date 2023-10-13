#include <assist/sofa/SofaObject.h>
#include <assist/sofa/SofaFactory.h>
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

PinSofaObject::PinSofaObject(const BaseLink::InitLink & init,SofaObject * obj)
: assist::core::BaseDataLinkIn(init)
, m_internalData(this)
, m_object(obj)
, m_caster(core::helper::CanCast::create(typeid(SofaRoot))) {
    init.m_owner->registerInputLink(this);
}

void PinSofaObject::save_connection(core::helper::TreeElement::SPtr root) {
    if (m_object->isDynamic()) return;
    assist::core::BaseDataLinkIn::save_connection(root);
}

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

    return sofa;
}


core::BaseDataContainer * PinSofaObject::getLinked() const {
    if (m_object->getSofaObject()->getContext() == NULL) return NULL;

    for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
        if (std::shared_ptr<core::DataNode<SofaRoot>> data = std::dynamic_pointer_cast<core::DataNode<SofaRoot> >(*it)) {
            if (m_object->getSofaObject()->getContext() == data->getValue().getRoot()) return data.get();
        }
    }

    for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
        if (SofaNode::SPtr sofanode = std::dynamic_pointer_cast<SofaNode>(*it)) {
            if (m_object->getSofaObject()->getContext() == sofanode->d_context.getValue().getRoot())
                return &sofanode->d_context;
        }
    }

    return NULL;
}


bool PinSofaObject::canConnect(const std::type_info & l) {
    return m_caster->canCast(l);
}

void PinSofaObject::connect(core::BaseDataContainer * l) {
    if (core::DataNode<SofaRoot> * data = dynamic_cast<core::DataNode<SofaRoot> *>(l)) {
        data->getValue().getRoot()->addObject(m_object->getSofaObject());
    } else if (core::BaseTDataContainer<SofaNode::DataSofaNode> * data = dynamic_cast<core::BaseTDataContainer<SofaNode::DataSofaNode> *>(l)) {
        data->getValue().getRoot()->addObject(m_object->getSofaObject());
    }
}

void PinSofaObject::disconnect(core::BaseDataContainer * ) {
    if (m_object->getSofaObject()->getContext() == NULL) return;

    m_object->getSofaObject()->getContext()->removeObject(m_object->getSofaObject());
}

}
