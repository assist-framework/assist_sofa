#pragma once

#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class SofaEventVisitor : public core::TaskNode {
public:

    SignalIn<SofaVisitorEvent> d_in;

    SofaEventVisitor()
    : d_in(initSignal(&d_in,"root","")) {

        installTask("ProcessSofaEvent",[this](core::TaskEvent*) {

        })
        .addInputs(core::TaskInput_OnSignal::create({&d_in}));
    }


};

}
