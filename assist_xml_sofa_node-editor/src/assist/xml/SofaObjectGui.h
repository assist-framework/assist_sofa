#pragma once
#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/xml/BaseNodeGui.h>
#include <assist/xml/core/ParamsContainer.h>

namespace assist::xml {

bool save(visual::SofaObjectRefGui * gui, TreeElement * baseNodeGui) {
    auto object = gui->getNode();
    if (!object) return false;

    auto elm = baseNodeGui->createChild("Object");
    elm->setAttribute("name",object->getName());
    save((core::InternalData*)gui,elm);

    return true;
}

bool load(visual::SofaObjectRefGui * /*gui*/, TreeElement * /*loadedInternalData*/) {
    return true;
}

}
