
if(DEFINED ASSIST_NEW_BUILD)
    include("${CMAKE_CURRENT_LIST_DIR}/sofaNewBuild.cmake")
else()
    include("${CMAKE_CURRENT_LIST_DIR}/sofaOldBuild.cmake")
endif()

