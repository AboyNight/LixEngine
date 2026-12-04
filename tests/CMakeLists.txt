add_executable(lix_tests
    test_main.cpp
    test_math.cpp
    test_scene.cpp
)
target_link_libraries(lix_tests PRIVATE lixengine)
add_test(NAME lix_tests COMMAND lix_tests)
