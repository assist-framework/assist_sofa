#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/xml/BaseNodeGui.h>

namespace assist::xml {

bool save(visual::SofaRootNodeGui * gui, TreeElement::SPtr baseNodeGui) {
    auto root = gui->getNode().lock();
    if (!root) return false;

    save((visual::BaseNodeGui*)gui,baseNodeGui);

    for (auto it=root->getSofaObject()->object.begin();it!=root->getSofaObject()->object.end();it++) {
        auto * assist = gui->getGuiObject(*it).get();
        xml::XMLFactory::save(assist,typeid(*assist),baseNodeGui);
    }

    for (auto it=root->getSofaObject()->child.begin();it!=root->getSofaObject()->child.end();it++) {
        auto assist = gui->getGuiNode(*it).get();
        xml::XMLFactory::save(assist,typeid(*assist),baseNodeGui);
    }

    return true;
}

bool load(visual::SofaRootNodeGui * gui, TreeElement::SPtr loadedInternalData) {
    load((visual::BaseNodeGui*) gui,loadedInternalData);

//    for (auto it=loadedInternalData->attributes().cbegin();it!=loadedInternalData->attributes().cend();it++) {
//        if (it->first == "position") continue;
//        if (it->first == "size") continue;
//        if (it->first == "name") continue;

//        if (auto p = gui->getParam(it->first).lock()) {
//            xml::XMLFactory::load(p,loadedInternalData);
//        } else {
//            std::cerr << "SofaRootNodeGui has no attribute " << it->first << ". cannot load attribute in node " << gui->getName() << std::endl;
//        }
//    }

//    auto & p = gui->getContextParams()[""];
//    loadedInternalData->getAttribute("position",p.position);
//    loadedInternalData->getAttribute("size",p.size);

//    for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
//        auto c = loadedInternalData->childs()[i];
//        if (c->Value() == "Param") {
//            std::string cid("");
//            c->getAttribute("context",cid);
//            auto & param = gui->getContextParams()[cid];
//            c->getAttribute("position",param.position);
//            c->getAttribute("size",param.size);
//        }
//    }

    return true;
}

}
