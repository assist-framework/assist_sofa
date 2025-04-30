#pragma once

#include <assist/core/type/Vec.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/Context.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLMenu.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/interaction/InteractionFactory.h>
#include <assist/sofa/gl/SofaObjectDrawer.h>
#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/sofa/widget/SofaDataWidget.h>

namespace assist::sofaplugin {

class SofaDisplayFlag : public core::InternalData {
public:

    typedef std::shared_ptr<SofaDisplayFlag> SPtr;
    typedef std::shared_ptr<SofaDisplayFlag> WPtr;

    bool getFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        if (it==m_flags.cend()) return false;
        return it->second;
    }

    void setFlag(const std::string & str,bool v) {
        m_flags[str] = v;
    }

    bool hasFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        return it!=m_flags.cend();
    }

    friend inline std::istream& operator>>(std::istream& in,  SofaDisplayFlag & map) {
        std::string tempVal;

        map.m_flags.clear();
        while(std::getline(in, tempVal, ' '))
        {
            map.m_flags[tempVal] = true;
        }
        return in;
    }

    friend inline std::ostream& operator<<(std::ostream& out, const SofaDisplayFlag& map) {
        for(auto item : map.m_flags)
            if(item.second)
                out<<item.first<<" ";
        return out;
    }

    //    SofaDisplayFlag & operator=(const SofaDisplayFlag& m) {
    //        clear();
    //        for(auto it=m.cbegin();it!=m.cend();it++) {
    //            (*this)[it->first] = it->second;
    //        }
    //        return *this;
    //    }

private:
    std::map<std::string,bool> m_flags;
};

}
 
