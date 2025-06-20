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
    sofa::core::objectmodel::BaseObjectDescription desc;
    for (auto it = parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
        desc.setAttribute(it->first,it->second);
    }

    node->parse(&desc);
    node->internalData().create<LoadedSofaValue>(parent);

    for (auto it=parent->childs().cbegin();it!=parent->childs().cend();it++) {
        load_sofa_object(node,*it);
    }

    return true;
}

bool save(sofaplugin::AssistNode * node,TreeElement::SPtr root) {
    return save_node(node,root);
}

}
