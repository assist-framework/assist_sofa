#pragma once
#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/xml/XML_BaseNodeGui.h>
#include <assist/xml/XML_InternalData.h>

namespace assist::xml {

namespace XML_SofaObjectRefGui {

    // bool save(visual::SofaObjectRefGui * gui, TreeElement * baseNodeGui) {
    //     auto object = gui->getNode();
    //     if (!object) return false;

    //     auto elm = baseNodeGui->addChild(object->getClassName());
    //     elm->writeAttribute("name",object->getName());
    //     XML_InternalData::save(gui,elm);

    //     return true;
    // }

    // bool load(visual::SofaObjectRefGui * sofa, TreeElement * loadedInternalData) {
    //     // XML_InternalData::load(sofa,loadedInternalData);

    //     return true;
    // }

    // static void initPlugin(void) __attribute__((constructor));
    // static void initPlugin(void) {
    //     XMLLoadFactory::add<visual::SofaObjectRefGui>(&load);
    //     XMLSaveFactory::add<visual::SofaObjectRefGui>(&save);
    // }

}

}
