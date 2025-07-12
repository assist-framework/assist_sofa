#pragma once

/* Contains SOFA to Assist and Assist to SOFA conversions for TypeConv */

#include <assist/core/factory/TypeConvFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

template<class FLOW_T,class SOFA_T>
void fromSofa(FLOW_T & d_flow,const SOFA_T & d_sofa) { d_flow = d_sofa; }

template<class FLOW_T,class SOFA_T>
void toSofa(const FLOW_T & d_flow,SOFA_T & d_sofa) { d_sofa = d_flow; }

class RegisterSofaTypeConversion {
public:
    template<class FLOW_T,class SOFA_T>
            RegisterSofaTypeConversion add() {

                core::TypeConvFactory::RegisterConversion("")
                .add<FLOW_T,SOFA_T>([](const FLOW_T * in,SOFA_T * out) {
                    toSofa<FLOW_T,SOFA_T>(*in,*out);
                });

                core::TypeConvFactory::RegisterConversion("")
                .add<SOFA_T,FLOW_T>([](const SOFA_T * in,FLOW_T * out) {
                    fromSofa<FLOW_T,SOFA_T>(*out,*in);
                });

                return *this;
            }

            operator int() { return 0; }
};

}
