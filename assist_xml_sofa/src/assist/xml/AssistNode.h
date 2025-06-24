#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/xml/ConnectionLoading.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/xml/SofaRoot.h>

namespace assist::xml {

bool load(sofaplugin::AssistNode * node,TreeElement::SPtr parent) {
    node->internalData().create<LoadedSofaValue>(parent);
    return true;
}

bool save(sofaplugin::AssistNode * node,TreeElement::SPtr root) {
    return save_node(node,root);
}

}
