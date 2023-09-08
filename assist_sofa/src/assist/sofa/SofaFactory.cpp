#include <assist/sofa/SofaFactory.h>

namespace assist::sofaplugin {

SofaFactory * SofaFactory::getInstance() {
    static SofaFactory s_sofa_factory;

    return &s_sofa_factory;
}

int sofa_factory = core::ObjectFactory::register_factory<SofaFactory>(SofaFactory::getInstance());

}
