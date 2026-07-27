#pragma once

#include <assist/core/model/Base.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_BaseNodeGui.h>
#include <assist/ast/binding/AST_SofaNodeGui.h>

namespace assist::ast {

namespace AST_SofaRootNodeGui {

    bool save(visual::SofaRootNodeGui * gui, AstElement * elmt) {
        auto baseNodeGui = elmt->as<AstInternalDataElement>();
        if (! baseNodeGui) return false;

        auto root = dynamic_cast<sofaplugin::SofaRoot*>(gui->getNode());
        if (!root) return false;

        AST_BaseNodeGui::save(gui,baseNodeGui);

        for (auto it=root->getSofaObject()->object.begin();it!=root->getSofaObject()->object.end();it++) {
            auto assist = gui->getGuiObject((*it).get());
            AstSaveFactory::invoke(assist,typeid(*assist),baseNodeGui);
        }

        for (auto it=root->getSofaObject()->child.begin();it!=root->getSofaObject()->child.end();it++) {
            auto assist = gui->getGuiNode((*it).get());

            auto elm = AstInternalDataElement::create("Node");
            baseNodeGui->addChild(elm);
            AstSaveFactory::invoke(assist,typeid(*assist),elm.get());
        }

        return true;
    }

    bool load(visual::SofaRootNodeGui * root, AstElement * elmt) {
        auto loadedInternalData = elmt->as<AstInternalDataElement>();
        if (! loadedInternalData) return false;

        auto n = dynamic_cast<sofaplugin::SofaRoot*>(root->getNode());
        if (!n) return false;

        AST_BaseNodeGui::load(root,loadedInternalData);

        for (auto c : loadedInternalData->getChilds()) {
            auto attr_name = c->getAttribute("name");
            if (!attr_name || !attr_name->hasValue()) {
                std::cerr << "[AST Loader] Cannot load visual object " << loadedInternalData->getClassName() << " with empty name param" << std::endl;
                continue;
            }

            std::string name = attr_name->getValue();

            if (c->getClassName() == "Node") {
                sofa::simulation::Node::SPtr node =n->getSofaObject()->getChild(name);
                if (!node) {
                    std::cerr << "[AST Loader] Cannot find node with name = " << name << std::endl;
                    continue;
                }

                auto assist_sofa= sofaplugin::toAssistNode(node);
                if (! assist_sofa) {
                    std::cerr << "[AST Loader] Cannot get assist_sofa for node " << name << std::endl;
                    continue;
                }

                visual::SofaNodeRefGui * ogui = assist_sofa->internalData().get_or_create<visual::SofaNodeRefGui>(assist_sofa);
                if (! ogui) {
                    std::cerr << "[AST Loader] Cannot create NodeGui for sofa node " << name << std::endl;
                    continue;
                }

                AstLoadFactory::invoke(ogui,c.get());
            } else {
                sofa::core::objectmodel::BaseObject * obj =n->getSofaObject()->getObject(name);
                if (!obj) {
                    std::cerr << "[AST Loader] Cannot find object with name = " << name << std::endl;
                    continue;
                }

                auto assist_sofa= sofaplugin::toAssistObject(obj);
                if (! assist_sofa) {
                    std::cerr << "[AST Loader] Cannot get assist_sofa for object " << name << std::endl;
                    continue;
                }

                visual::SofaObjectRefGui * ogui = assist_sofa->internalData().get_or_create<visual::SofaObjectRefGui>(assist_sofa);
                if (! ogui) {
                    std::cerr << "[AST Loader] Cannot create NodeGui for sofa object " << name << std::endl;
                    continue;
                }

                AstLoadFactory::invoke(ogui,c.get());
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<visual::SofaRootNodeGui>(&load);
        AstSaveFactory::add<visual::SofaRootNodeGui>(&save);

    }


}

}
