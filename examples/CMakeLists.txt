add_executable(showcase showcase/main.cpp)
target_link_libraries(showcase PRIVATE lixengine)
set_target_properties(showcase PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_executable(platformer
    platformer/main.cpp
    platformer/PlayerController.cpp
    platformer/SpinScript.cpp
)
target_link_libraries(platformer PRIVATE lixengine)
set_target_properties(platformer PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
