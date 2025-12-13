#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/xml/SofaRoot.h>

namespace assist::xml {


namespace XML_AssistNode {

    bool load(sofaplugin::AssistNode * node,TreeElement * parent) {
        node->internalData().create<LoadedSofaValue>(parent);
        return true;
    }

    bool save(sofaplugin::AssistNode * node,TreeElement * root) {

        TreeElement * sub_node = root->createChild("Node");

        //restore xml attributes
        if (auto loaded = node->internalData().get<LoadedSofaValue>()) {
            for (auto it=loaded->getLoaded()->attributes().cbegin();it!=loaded->getLoaded()->attributes().cend();it++) {
                sub_node->setAttribute(it->first,it->second);
            }
        }
        // XMLSaveFactory::invoke(node,sub_node);

        // return XML_SofaRoot::save_node(node,root);

        for (unsigned i=0;i<node->getSofaObject()->object.size();i++) {
            sofaplugin::BaseAssistSofaWrapper * assist = sofaplugin::toAssist(node->getSofaObject()->object[i]);
            XMLSaveFactory::invoke(assist,sub_node);
        }

        for (unsigned i=0;i<node->getSofaObject()->child.size();i++) {
            XMLSaveFactory::invoke(node->getSofaObject()->child[i].get(),sub_node);
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<sofaplugin::AssistNode>(&load);
        XMLSaveFactory::add<sofaplugin::AssistNode>(&save);
    }

}

}
