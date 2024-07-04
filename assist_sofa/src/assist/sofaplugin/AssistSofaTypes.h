#pragma once

/* Contains SOFA to Assist and Assist to SOFA conversions for TypeConv */

#include <assist/core/factory/TypeConvFactory.h>

namespace assist::sofaplugin {

//template<class FLOW_T,class SOFA_T>
//void fromSofa(FLOW_T & d_flow,const SOFA_T & d_sofa) { d_flow = d_sofa; }

//template<class FLOW_T,class SOFA_T>
//void toSofa(const FLOW_T & d_flow,SOFA_T & d_sofa) { d_sofa = d_flow; }

//class RegisterSofaTypeConversion {
//public:
//    template<class FLOW_T,class SOFA_T>
//            RegisterSofaTypeConversion add() {

//                core::TypeConvFactory::RegisterConversion("")
//                .add<FLOW_T,SOFA_T>([](const FLOW_T * in,SOFA_T * out) {
//                    toSofa<FLOW_T,SOFA_T>(*in,*out);
//                });

//                core::TypeConvFactory::RegisterConversion("")
//                .add<SOFA_T,FLOW_T>([](const SOFA_T * in,FLOW_T * out) {
//                    fromSofa<FLOW_T,SOFA_T>(*out,*in);
//                });

//                return *this;
//            }

//            operator int() { return 0; }
//};

class SofaAssistCompat {
public:

    class Register {
    public:
        template<class ASSIST,class SOFA>
        Register & add() {
            getSofaAssistCompat()->m_assist_sofa_compat[&typeid(ASSIST)].insert(&typeid(SOFA));
            return *this;
        }

        operator int() { return 0; }
    };

    template<class ASSIST>
    static bool isCompat(const std::type_info & sofa) {
        return isCompat(typeid(ASSIST),sofa);
    }

    static bool isCompat(const std::type_info & assist,const std::type_info & sofa) {
        auto it = getSofaAssistCompat()->m_assist_sofa_compat.find(&assist);
        if (it == getSofaAssistCompat()->m_assist_sofa_compat.cend()) return false;

        auto it2 = it->second.find(&sofa);
        if (it2 == it->second.cend()) return false;

        return true;
    }

    static SofaAssistCompat * getSofaAssistCompat();

private:
    SofaAssistCompat() {}

    std::map<const std::type_info *, std::set<const std::type_info *> > m_assist_sofa_compat;
};


}
