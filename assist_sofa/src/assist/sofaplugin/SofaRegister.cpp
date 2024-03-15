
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

namespace assist::sofaplugin {

//class AssistFreeMotionAnimationLoop : public SofaObject {
//public:

//    //Creation from sofa
//    AssistFreeMotionAnimationLoop(sofa::component::animationloop::FreeMotionAnimationLoop * obj,bool ref)
//    : SofaObject(obj,ref) {
//        std::cout << "I create a FM in assist" << std::endl;
//    }

//};

//int sofaRegClass = SofaFactory::RegisterClass()
//.add_sofa<sofa::component::animationloop::FreeMotionAnimationLoop,AssistFreeMotionAnimationLoop>();

}

