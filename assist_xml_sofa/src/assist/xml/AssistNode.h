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
        node->internalData().create<XML_SofaRoot::LoadedSofaValue>(parent);
        return true;
    }

    bool save(sofaplugin::AssistNode * node,TreeElement * root) {
        return XML_SofaRoot::save_node(node,root);
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<sofaplugin::AssistNode>(&load);
        XMLSaveFactory::add<sofaplugin::AssistNode>(&save);
    }

}

}
