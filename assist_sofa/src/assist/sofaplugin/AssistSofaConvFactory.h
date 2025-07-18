#pragma once
#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <typeindex>

namespace assist::sofaplugin {

class AssistSofaConvFactory  {
public:

    static AssistSofaConvFactory * getFactory();

    class Register {
    public:
        template<class ASSIST,class SOFA>
        Register add() {
            getFactory()->add<ASSIST,SOFA>();
            return *this;
        }

        operator int() { return 0; }
    };

    static bool canCast(const std::type_info & t1,const std::type_info & t2) {
        // std::cout << "can cast " << core::helper::NameDecoder::decodeFullClassName(t1) << "to " << core::helper::NameDecoder::decodeFullClassName(t2) << std::endl;
        if (t1 == t2) return true;
        return getFactory()->internalCanCast(t1,t2);
    }

private:
    AssistSofaConvFactory() {}

    template<class T1,class T2>
    void add() {
        m_compat[typeid(T1)].insert(typeid(T2));
        m_compat[typeid(T2)].insert(typeid(T1));
    }

    std::map<std::type_index,std::set<std::type_index>> m_compat;

    inline bool internalCanCast(const std::type_info & t1,const std::type_info & t2) {
        auto it1 = m_compat.find(t1);
        if (it1 == m_compat.end()) return false;
        auto it2 = it1->second.find(t2);
        return it2 != it1->second.end();
    }
};

}
