#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/Context.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {
class AssistSofaBlock : public core::BlockNode {
public:

    struct BlockSofaInit {

        BlockSofaInit(sofa::simulation::Node * p,const char * n)
        : parent(p)
        , name(n)
        {}

        template<class T>
        inline operator T &() const {
            auto obj = sofa::core::objectmodel::New<T>();
            if(name) obj->setName(name);
            parent->addObject(obj);
            return *boost::dynamic_pointer_cast<T>(obj);
        }

        inline operator sofaplugin::AssistSofaNode &() const {
            auto obj = sofa::core::objectmodel::New<sofaplugin::AssistSofaNode>();
            if(name) obj->setName(name);
            parent->addChild(obj);
            return *boost::dynamic_pointer_cast<sofaplugin::AssistSofaNode>(obj);
        }

        sofa::simulation::Node * parent;
        const char * name;
    };

    template<class OWNER>
    static BlockSofaInit add_sofa(OWNER & parent, const char * name = NULL) {
        return BlockSofaInit(parent.getSofaObject(),name);
    }

    static BlockSofaInit add_sofa(sofaplugin::AssistSofaNode & parent, const char * name = NULL) {
        return BlockSofaInit(parent.getSofaObject(),name);
    }

};

}

