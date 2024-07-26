#pragma once

#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class SofaEventVisitor : public core::TaskNode {
public:

    SignalIn<SofaVisitorEvent> d_in;

    SofaEventVisitor()
    : d_in(initLink(&d_in,"root","")) {}


};

}
