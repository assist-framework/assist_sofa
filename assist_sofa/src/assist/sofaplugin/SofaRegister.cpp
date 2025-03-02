
////////////////////////////////////////////////////////
///////Evil hack to access private members            //
///////Redefine all the private members as public !!! //
////////////////////////////////////////////////////////
//#define private public
//#define protected public

//#include <sofa/core/objectmodel/BaseObject.h>

//#undef protected
//#undef private


#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaObject.h>
#include <sofa/component/animationloop/FreeMotionAnimationLoop.h>
#include <sofa/simulation/DefaultAnimationLoop.h>

namespace assist::sofaplugin {

class AssistDefaultLoop : public SofaObjectWrapper<sofa::simulation::DefaultAnimationLoop> {
public:

    SignalOut<TaskEvent_Any> d_signal;

    //Creation from sofa
    AssistDefaultLoop(sofa::core::objectmodel::BaseObject * obj)
    : SofaObjectWrapper<sofa::simulation::DefaultAnimationLoop>(obj)
    , d_signal(initSignal(&d_signal, "signal","signal test")) {
        std::cout << "I create a FM in assist : " << this << std::endl;
    }

};

int sofaRegClass = SofaFactory::RegisterClass()
.add_sofa<sofa::simulation::DefaultAnimationLoop,AssistDefaultLoop>();

}

