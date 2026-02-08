#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/xml/SofaRoot.h>

namespace assist::xml {


namespace XML_AssistNode {

    bool load(sofaplugin::AssistSofaNode * node,TreeElement * parent) {
        node->internalData().create<LoadedSofaValue>(parent);
        return true;
    }

    bool save(sofaplugin::AssistSofaNode * node,TreeElement * root) {
        //restore xml attributes
        if (auto loaded = node->internalData().get<LoadedSofaValue>()) {
            for (auto it=loaded->getLoaded()->attributes().cbegin();it!=loaded->getLoaded()->attributes().cend();it++) {
                root->setAttribute((*it)->Value(),(*it)->get());
            }
        }

        for (unsigned i=0;i<node->getSofaObject()->object.size();i++) {
            sofaplugin::BaseAssistSofaWrapper * assist = sofaplugin::toAssist(node->getSofaObject()->object[i]);
            auto sofa = root->createChild(assist->getClassName());
            XMLSaveFactory::invoke(assist,sofa);
        }

        for (unsigned i=0;i<node->getSofaObject()->child.size();i++) {
            auto n = root->createChild("Node");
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
