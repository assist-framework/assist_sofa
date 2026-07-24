#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/ast/binding/AST_BaseNodeGui.h>

namespace assist::ast {

namespace AST_SofaNodeRefGui {

    bool save(visual::SofaNodeRefGui * gui, AstElement * elmt) {
        auto baseNodeGui = elmt->as<AstInternalDataElement>();
        if (! baseNodeGui) return false;

        auto root = gui->getSofaNode();
        if (!root) return false;

        AST_BaseNodeGui::save(gui,baseNodeGui);
        auto attr_name = AstAttribute::create("name");
        attr_name->setValue(gui->getSofaNode()->getName());
        attr_name->bind(gui);
        baseNodeGui->addAttribute(attr_name);

        auto & objects = root->object;
        for (auto it=objects.begin();it!=objects.end();it++) {
            auto assist = gui->getGuiObject(*it);
            AstSaveFactory::invoke(assist,typeid(*assist),baseNodeGui);
        }

        auto & childs = root->child;
        for (auto it=childs.begin();it!=childs.end();it++) {
            auto assist = gui->getGuiNode(*it);

            auto celm = AstInternalDataElement::create("Node");
            baseNodeGui->addChild(celm);

            AstSaveFactory::invoke(assist,typeid(*assist),celm.get());
        }

        return true;
    }

    bool load(visual::SofaNodeRefGui * gui, AstElement * elmt) {
        auto loadedInternalData = elmt->as<AstInternalDataElement>();
        if (! loadedInternalData) return false;

        auto n = gui->getSofaNode();
        if (!n) return false;

        AST_BaseNodeGui::load(gui,loadedInternalData);

        for (auto c : loadedInternalData->getChilds()) {
            auto attr_name = c->getAttribute("name");
            if (!attr_name || !attr_name->hasValue()) {
                std::cerr << "[AST Loader] Cannot load NodeEd object " << loadedInternalData->getClassName() << " with empty name param" << std::endl;
                continue;
            }

            std::string name = attr_name->getValue();

            if (c->getClassName() == "Node") {
                sofa::simulation::Node::SPtr node =n->getChild(name);
                if (!node) {
                    std::cerr << "Cannot find node with name = " << name << std::endl;
                    continue;
                }

                auto assist_sofa = sofaplugin::toAssistNode(node);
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
                sofa::core::objectmodel::BaseObject * obj = n->getObject(name);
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
        AstLoadFactory::add<visual::SofaNodeRefGui>(&load);
        AstSaveFactory::add<visual::SofaNodeRefGui>(&save);
    }

}

}
