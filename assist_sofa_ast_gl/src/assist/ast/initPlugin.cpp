#include <assist/ast/binding/AST_SofaCustomGui.h>

namespace assist::ast {

// Keep a load-time initializer so future AST/GL registrations are executed
// when the plugin is loaded. The binding is currently disabled.
bool assistSofaAstGlInitializedAtLoad = []() {
    // AstFactory::add<sofaplugin::SofaDisplayFlag>(&save, &load);
    return true;
}();

}
