#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/model/Context.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {

class AssistSofaContext : public core::BaseNodeContext {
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

        inline operator sofa::simulation::Node &() const {
            auto obj = sofa::core::objectmodel::New<sofa::simulation::Node>();
            if(name) obj->setName(name);
            parent->addChild(obj);
            return *obj.get();
        }

        sofa::simulation::Node * parent;
        const char * name;
    };

    template<class OWNER>
    static BlockSofaInit add_sofa(OWNER & parent, const char * name = NULL) {
        return BlockSofaInit(parent.getSofaObject(),name);
    }

    static BlockSofaInit add_sofa(sofa::simulation::Node & parent, const char * name = NULL) {
        return BlockSofaInit(&parent,name);
    }

};


}

