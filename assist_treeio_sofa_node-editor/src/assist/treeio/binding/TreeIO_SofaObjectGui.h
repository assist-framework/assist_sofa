#pragma once
#include <assist/core/model/Base.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/treeio/binding/TreeIO_BaseNodeGui.h>
#include <assist/treeio/binding/TreeIO_InternalData.h>

namespace assist::treeio {

namespace TreeIO_SofaObjectRefGui {

    // bool save(visual::SofaObjectRefGui * gui, TreeElement * baseNodeGui) {
    //     auto object = gui->getNode();
    //     if (!object) return false;

    //     auto elm = baseNodeGui->addChild(object->getClassName());
    //     elm->writeAttribute("name",object->getName());
    //     TreeIO_InternalData::save(gui,elm);

    //     return true;
    // }

    // bool load(visual::SofaObjectRefGui * sofa, TreeElement * loadedInternalData) {
    //     // TreeIO_InternalData::load(sofa,loadedInternalData);

    //     return true;
    // }

    // static void initPlugin(void) __attribute__((constructor));
    // static void initPlugin(void) {
    //     TreeIOLoadFactory::add<visual::SofaObjectRefGui>(&load);
    //     TreeIOSaveFactory::add<visual::SofaObjectRefGui>(&save);
    // }

}

}
