#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/xml/BaseNodeGui.h>
#include <assist/xml/SofaNodeGui.h>
#include <assist/sofa/SofaNodeRefGui.h>

namespace assist::xml {

bool save(visual::SofaRootNodeGui * gui, TreeElement::SPtr baseNodeGui) {
    auto root = gui->getNode().lock();
    if (!root) return false;

    save((visual::BaseNodeGui*)gui,baseNodeGui);

    for (auto it=root->getSofaObject()->object.begin();it!=root->getSofaObject()->object.end();it++) {
        auto * assist = gui->getGuiObject(*it).get();
        xml::XMLFactory::save(assist,typeid(*assist),baseNodeGui);
    }

    for (auto it=root->getSofaObject()->child.begin();it!=root->getSofaObject()->child.end();it++) {
        auto assist = gui->getGuiNode(*it).get();
        xml::XMLFactory::save(assist,typeid(*assist),baseNodeGui);
    }

    return true;
}

bool load(visual::SofaRootNodeGui * root, TreeElement::SPtr loadedInternalData) {
    auto n = root->getNode().lock();
    if (!n) return false;

    load((visual::BaseNodeGui*) root,loadedInternalData);

    for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
        auto c = loadedInternalData->childs()[i];
        std::string name;
        c->getAttribute("name",name);
        if (name.empty()) {
            std::cerr << "Cannot load visual object with empty name param" << std::endl;
            continue;
        }

        if (c->Value() == "Object") {
            sofa::core::objectmodel::BaseObject * obj =n->getSofaObject()->getObject(name);
            if (!obj) {
                std::cerr << "Cannot find object with name = " << name << std::endl;
                continue;
            }

            auto assist_sofa= sofaplugin::toAssist(obj);
            if (! assist_sofa) {
                std::cerr << "Cannot get assist_sofa for object " << name << std::endl;
                continue;
            }

            visual::SofaObjectRefGui::SPtr ogui = assist_sofa->internalData().get_or_create<visual::BaseNodeGui,visual::SofaObjectRefGui>(assist_sofa);
            if (! ogui) {
                std::cerr << "Cannot create NodeGui for sofa object " << name << std::endl;
                continue;
            }

            xml::XMLFactory::load(ogui,c);
        } else if (c->Value() == "Node") {
            sofa::simulation::Node::SPtr node =n->getSofaObject()->getChild(name);
            if (!node) {
                std::cerr << "Cannot find node with name = " << name << std::endl;
                continue;
            }

            auto assist_sofa= sofa::core::objectmodel::SPtr_dynamic_cast<sofaplugin::AssistNode>(node);
            if (! assist_sofa) {
                std::cerr << "Cannot get assist_sofa for node " << name << std::endl;
                continue;
            }

            visual::SofaNodeRefGui::SPtr ogui = assist_sofa->internalData().get_or_create<visual::BaseNodeGui,visual::SofaNodeRefGui>(assist_sofa);
            if (! ogui) {
                std::cerr << "Cannot create NodeGui for sofa node " << name << std::endl;
                continue;
            }

            xml::XMLFactory::load(ogui,c);
        } else {
            std::cerr << "Cannot load sofa internal child with value = " << c->Value() << std::endl;
        }
    }

    return true;
}

}
