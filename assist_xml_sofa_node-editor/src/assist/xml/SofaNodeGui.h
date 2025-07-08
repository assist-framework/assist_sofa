#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/xml/BaseNodeGui.h>
#include <assist/xml/core/ParamsContainer.h>

namespace assist::xml {

bool save(visual::SofaNodeRefGui * gui, TreeElement::SPtr baseNodeGui) {
    auto root = gui->getNode();
    if (!root) return false;

    auto elm = TreeElement::create("SofaNode");

    save((visual::BaseNodeGui*)gui,elm);
    elm->setAttribute("name", root->getPathName());

    auto & objects = root->getSofaObject()->object;
    for (auto it=objects.begin();it!=objects.end();it++) {
        auto assist = gui->getGuiObject(*it).get();
        xml::XMLFactory::save(assist,typeid(*assist),elm);
    }

    auto & childs = root->getSofaObject()->child;
    for (auto it=childs.begin();it!=childs.end();it++) {
        auto assist = gui->getGuiNode(*it).get();
        xml::XMLFactory::save(assist,typeid(*assist),elm);
    }

    baseNodeGui->insertEndChild(elm);

    return true;
}

bool load(visual::SofaNodeRefGui * gui, TreeElement::SPtr loadedInternalData) {



    xml::load((visual::BaseNodeGui*)gui,loadedInternalData);

    return true;
}

}
