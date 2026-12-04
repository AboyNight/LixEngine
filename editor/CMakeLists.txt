add_library(lixeditor STATIC
    Editor.cpp
)
target_include_directories(lixeditor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lixeditor PUBLIC lixengine imgui ImGuizmo)

add_executable(lix-editor main.cpp)
target_link_libraries(lix-editor PRIVATE lixeditor)
set_target_properties(lix-editor PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
