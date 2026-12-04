#include "lix/Render/GL.hpp"
#include "lix/Core/Log.hpp"

namespace lix::gl {

#define LIX_GL_DEFINE_PROC(type, name) type name = nullptr;
LIX_GL_PROC_LIST(LIX_GL_DEFINE_PROC)
#undef LIX_GL_DEFINE_PROC

bool Load(void* (*proc)(const char*)) {
#define LIX_GL_LOAD_PROC(type, name)                                                       \
    name = reinterpret_cast<type>(proc("gl" #name));                                       \
    if (!name) {                                                                           \
        LIX_ERROR("OpenGL: echec du chargement de %s", #name);                             \
        return false;                                                                      \
    }
    LIX_GL_PROC_LIST(LIX_GL_LOAD_PROC)
#undef LIX_GL_LOAD_PROC
    return true;
}

} // namespace lix::gl
