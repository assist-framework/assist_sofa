#pragma once

#include <assist/sofaplugin/SofaNode.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::visual {
#ifdef NOGROUP
class SofaNodeGui : public GroupNodeGui {
public:

    SofaNodeGui(sofaplugin::SofaNode::SPtr node)
    : GroupNodeGui(node) {}

};
#endif

}

