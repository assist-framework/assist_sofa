#include <assist/sofaplugin/AssistSofaConvFactory.h>

namespace assist::sofaplugin {

AssistSofaConvFactory * AssistSofaConvFactory::getFactory()
{
    static AssistSofaConvFactory * s_factory = nullptr;
    if (s_factory == nullptr) {
        s_factory = new AssistSofaConvFactory();
    }
    return s_factory;
}

} // namespace assist::sofaplugin
