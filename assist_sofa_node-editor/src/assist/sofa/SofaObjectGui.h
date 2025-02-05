#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>

namespace assist::visual {

class SofaObjectGui : public NodeTaskGui {
public:

    SofaObjectGui(sofaplugin::SofaObject::SPtr node)
    : NodeTaskGui(node) {}

};


}

