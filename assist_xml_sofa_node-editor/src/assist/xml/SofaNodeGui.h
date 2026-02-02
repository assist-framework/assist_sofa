#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/xml/BaseNodeGui.h>

namespace assist::xml {

namespace XML_SofaNodeRefGui {

    bool save(visual::SofaNodeRefGui * gui, TreeElement * baseNodeGui) {
        auto root = gui->getNode();
        if (!root) return false;

        auto elm = baseNodeGui->createChild("Node");

        XML_BaseNodeGui::save(gui,elm);
        elm->setAttribute("name", root->getName());

        auto & objects = root->getSofaObject()->object;
        for (auto it=objects.begin();it!=objects.end();it++) {
            auto assist = gui->getGuiObject(*it).get();
            xml::XMLSaveFactory::invoke(assist,typeid(*assist),elm);
        }

        auto & childs = root->getSofaObject()->child;
        for (auto it=childs.begin();it!=childs.end();it++) {
            auto assist = gui->getGuiNode(*it).get();
            xml::XMLSaveFactory::invoke(assist,typeid(*assist),elm);
        }

        return true;
    }

    bool load(visual::SofaNodeRefGui * gui, TreeElement * loadedInternalData) {
        auto n = gui->getNode();
        if (!n) return false;

        XML_BaseNodeGui::load(gui,loadedInternalData);

        for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
            auto c = loadedInternalData->childs()[i];
            std::string name;
            c->getAttribute("name",name);
            if (name.empty()) {
                std::cerr << "Cannot load visual object with empty name param" << std::endl;
                continue;
            }

            if (c->Value() == "Object") {
                sofa::core::objectmodel::BaseObject * obj = n->getSofaObject()->getObject(name);
                if (!obj) {
                    std::cerr << "Cannot find object with name = " << name << std::endl;
                    continue;
                }

                auto assist_sofa= sofaplugin::toAssist(obj);
                if (! assist_sofa) {
                    std::cerr << "Cannot get assist_sofa for object " << name << std::endl;
                    continue;
                }

                visual::SofaObjectRefGui::SPtr ogui = assist_sofa->internalData().get_or_create<visual::SofaObjectRefGui>(assist_sofa);
                if (! ogui) {
                    std::cerr << "Cannot create NodeGui for sofa object " << name << std::endl;
                    continue;
                }

                xml::XMLLoadFactory::invoke(ogui,c);
            } else if (c->Value() == "Node") {
                sofa::simulation::Node::SPtr node =n->getSofaObject()->getChild(name);
                if (!node) {
                    std::cerr << "Cannot find node with name = " << name << std::endl;
                    continue;
                }

                auto assist_sofa= sofa::core::objectmodel::SPtr_dynamic_cast<sofaplugin::AssistSofaNode>(node);
                if (! assist_sofa) {
                    std::cerr << "Cannot get assist_sofa for node " << name << std::endl;
                    continue;
                }

                visual::SofaNodeRefGui::SPtr ogui = assist_sofa->internalData().get_or_create<visual::SofaNodeRefGui>(assist_sofa);
                if (! ogui) {
                    std::cerr << "Cannot create NodeGui for sofa node " << name << std::endl;
                    continue;
                }

                xml::XMLLoadFactory::invoke(ogui,c);
            } else {
                std::cerr << "Cannot load sofa internal child with value = " << c->Value() << std::endl;
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::SofaNodeRefGui>(&load);
        XMLSaveFactory::add<visual::SofaNodeRefGui>(&save);
    }

}

}
