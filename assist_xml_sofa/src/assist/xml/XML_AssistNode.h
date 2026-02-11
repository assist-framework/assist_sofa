#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/XML_SofaParamsWrapper.h>
#include <assist/xml/XML_SofaRoot.h>

namespace assist::xml {


namespace XML_AssistNode {

    bool load(sofaplugin::AssistSofaNode * node,TreeElement * parent) {
        node->internalData().create<LoadedSofaValue>(parent);
        return true;
    }

    bool save(sofaplugin::AssistSofaNode * node,TreeElement * root) {
        //restore xml attributes
        if (auto loaded = node->internalData().get<LoadedSofaValue>()) {
            for (auto attr : loaded->getLoaded()->attributes()) {
                root->setAttribute(attr->Value(),attr->get());
            }
        }

        for (unsigned i=0;i<node->getSofaObject()->object.size();i++) {
            sofaplugin::BaseAssistSofaWrapper * assist = sofaplugin::toAssist(node->getSofaObject()->object[i]);
            auto sofa = root->addChild(assist->getClassName());
            XMLSaveFactory::invoke(assist,sofa);
        }

        for (unsigned i=0;i<node->getSofaObject()->child.size();i++) {
            auto n = root->addChild("Node");
            XMLSaveFactory::invoke(node->getSofaObject()->child[i].get(),n);
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<sofaplugin::AssistSofaNode>(&load);
        XMLSaveFactory::add<sofaplugin::AssistSofaNode>(&save);
    }

}

}
