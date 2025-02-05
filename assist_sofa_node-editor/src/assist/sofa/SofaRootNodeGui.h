#pragma once

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::visual {

class SofaRootNodeGui : public GroupNodeGui {
public:

    SofaRootNodeGui(sofaplugin::SofaRoot::SPtr node)
    : GroupNodeGui(node) {}

};


}

