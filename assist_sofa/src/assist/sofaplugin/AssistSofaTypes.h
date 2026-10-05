#pragma once

/* Contains SOFA to Assist and Assist to SOFA conversions for TypeConv. */

#include <assist/core/factory/TypeConvFactory.h>
#include <assist/sofaplugin/AssistSofaConvFactory.h>
#include <sofa/type/vector.h>

namespace assist::sofaplugin {

template<class FLOW_T, class SOFA_T>
void fromSofa(FLOW_T & d_flow, const SOFA_T & d_sofa)
{
    d_flow = d_sofa;
}

template<class FLOW_T, class SOFA_T>
void toSofa(const FLOW_T & d_flow, SOFA_T & d_sofa)
{
    d_sofa = d_flow;
}

class RegisterSofaTypeConversion {
public:
    template<class FLOW_T, class SOFA_T>
    RegisterSofaTypeConversion add()
    {
        // Register the actual bidirectional conversion used by TypeConv and by
        // DataForceCast when an Assist value is copied to/from a SOFA BaseData.
        core::TypeConvFactory::RegisterConversion("")
            .add<FLOW_T, SOFA_T>([](const FLOW_T * in, SOFA_T * out) {
                toSofa<FLOW_T, SOFA_T>(*in, *out);
            });

        core::TypeConvFactory::RegisterConversion("")
            .add<SOFA_T, FLOW_T>([](const SOFA_T * in, FLOW_T * out) {
                fromSofa<FLOW_T, SOFA_T>(*out, *in);
            });

        // The SOFA BaseData wrapper has its own compatibility gate before it
        // requests the conversion.  Keep that gate synchronized here instead
        // of maintaining a second hand-written list in another translation
        // unit.  Every registered SOFA conversion is therefore immediately
        // usable when connecting an Assist Data to a native SOFA Data.
        AssistSofaConvFactory::Register().add<FLOW_T, SOFA_T>();

        return *this;
    }

    operator int() { return 0; }
};

} // namespace assist::sofaplugin
