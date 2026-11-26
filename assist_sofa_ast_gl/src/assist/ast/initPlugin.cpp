#include <assist/ast/binding/AST_SofaCustomGui.h>

namespace assist::ast {

static const bool initPluginAtLoad = []() {

    // AstFactory::add<sofaplugin::SofaDisplayFlag>(&save,&load);
    return true;
}();


}
