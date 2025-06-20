#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/xml/SofaNodeGui.h>
#include <assist/xml/SofaObjectGui.h>
#include <assist/xml/SofaRootGui.h>

namespace assist::xml {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

    XMLFactory::add<visual::SofaRootNodeGui>(&save,&load);
    XMLFactory::add<visual::SofaObjectRefGui>(&save,&load);
    XMLFactory::add<visual::SofaNodeRefGui>(&save,&load);

}


}
