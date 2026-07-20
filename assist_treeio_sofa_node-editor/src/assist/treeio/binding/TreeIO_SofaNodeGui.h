#pragma once

#include <assist/core/model/Base.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/treeio/binding/TreeIO_BaseNodeGui.h>

namespace assist::treeio {

namespace TreeIO_SofaNodeRefGui {

    bool save(visual::SofaNodeRefGui * gui, TreeElement * baseNodeGui) {
        auto root = gui->getSofaNode();
        if (!root) return false;

        TreeIO_BaseNodeGui::save(gui,baseNodeGui);
        baseNodeGui->writeAttribute("name",gui->getSofaNode()->getName());

        auto & objects = root->object;
        for (auto it=objects.begin();it!=objects.end();it++) {
            auto assist = gui->getGuiObject(*it);
            TreeIOSaveFactory::invoke(assist,typeid(*assist),baseNodeGui);
        }

        auto & childs = root->child;
        for (auto it=childs.begin();it!=childs.end();it++) {
            auto assist = gui->getGuiNode(*it);
            auto celm = baseNodeGui->addChild("Node");
            TreeIOSaveFactory::invoke(assist,typeid(*assist),celm);
        }

        return true;
    }

    bool load(visual::SofaNodeRefGui * gui, TreeElement * loadedInternalData) {
        auto n = gui->getSofaNode();
        if (!n) return false;

        TreeIO_BaseNodeGui::load(gui,loadedInternalData);

        for (auto c : loadedInternalData->childs()) {
            std::string name;
            c->readAttribute("name",name);
            if (name.empty()) {
                std::cerr << "Cannot load NodeEd object " << loadedInternalData->Value() << " with empty name param" << std::endl;
                continue;
            }

            if (c->Value() == "Node") {
                sofa::simulation::Node::SPtr node =n->getChild(name);
                if (!node) {
                    std::cerr << "Cannot find node with name = " << name << std::endl;
                    continue;
                }

                auto assist_sofa = sofaplugin::toAssistNode(node);
                if (! assist_sofa) {
                    std::cerr << "Cannot get assist_sofa for node " << name << std::endl;
                    continue;
                }

                visual::SofaNodeRefGui * ogui = assist_sofa->internalData().get_or_create<visual::SofaNodeRefGui>(assist_sofa);
                if (! ogui) {
                    std::cerr << "Cannot create NodeGui for sofa node " << name << std::endl;
                    continue;
                }

                TreeIOLoadFactory::invoke(ogui,c);
            } else {
                sofa::core::objectmodel::BaseObject * obj = n->getObject(name);
                if (!obj) {
                    std::cerr << "Cannot find object with name = " << name << std::endl;
                    continue;
                }

                auto assist_sofa= sofaplugin::toAssistObject(obj);
                if (! assist_sofa) {
                    std::cerr << "Cannot get assist_sofa for object " << name << std::endl;
                    continue;
                }

                visual::SofaObjectRefGui * ogui = assist_sofa->internalData().get_or_create<visual::SofaObjectRefGui>(assist_sofa);
                if (! ogui) {
                    std::cerr << "Cannot create NodeGui for sofa object " << name << std::endl;
                    continue;
                }

                TreeIOLoadFactory::invoke(ogui,c);
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        TreeIOLoadFactory::add<visual::SofaNodeRefGui>(&load);
        TreeIOSaveFactory::add<visual::SofaNodeRefGui>(&save);
    }

}

}
