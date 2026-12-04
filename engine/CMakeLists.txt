add_library(lixengine STATIC)

target_include_directories(lixengine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(lixengine PUBLIC
    glm
    glfw
    glcorearb
    stb
    nlohmann_json
)

target_compile_options(lixengine PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wno-unused-parameter>
)

include(src.cmake)
