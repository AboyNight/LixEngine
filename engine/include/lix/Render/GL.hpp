#pragma once

#include <GL/glcorearb.h>

namespace lix::gl {

// Resolves every function pointer below using the given proc-address callback
// (typically glfwGetProcAddress). Returns false if a mandatory function is missing.
bool Load(void* (*proc)(const char*));

// List of resolved OpenGL entry points (core 3.3 + what the renderer needs).
#define LIX_GL_PROC_LIST(X)                                                                 \
    /* shaders & programs */                                                                \
    X(PFNGLCREATESHADERPROC,          CreateShader)                                         \
    X(PFNGLDELETESHADERPROC,          DeleteShader)                                         \
    X(PFNGLSHADERSOURCEPROC,          ShaderSource)                                         \
    X(PFNGLCOMPILESHADERPROC,         CompileShader)                                        \
    X(PFNGLGETSHADERIVPROC,           GetShaderiv)                                          \
    X(PFNGLGETSHADERINFOLOGPROC,      GetShaderInfoLog)                                     \
    X(PFNGLCREATEPROGRAMPROC,         CreateProgram)                                        \
    X(PFNGLDELETEPROGRAMPROC,         DeleteProgram)                                        \
    X(PFNGLATTACHSHADERPROC,          AttachShader)                                         \
    X(PFNGLLINKPROGRAMPROC,           LinkProgram)                                          \
    X(PFNGLGETPROGRAMIVPROC,          GetProgramiv)                                         \
    X(PFNGLGETPROGRAMINFOLOGPROC,     GetProgramInfoLog)                                    \
    X(PFNGLUSEPROGRAMPROC,            UseProgram)                                           \
    X(PFNGLGETUNIFORMLOCATIONPROC,    GetUniformLocation)                                   \
    X(PFNGLGETATTRIBLOCATIONPROC,     GetAttribLocation)                                    \
    X(PFNGLUNIFORM1FPROC,             Uniform1f)                                            \
    X(PFNGLUNIFORM2FPROC,             Uniform2f)                                            \
    X(PFNGLUNIFORM3FPROC,             Uniform3f)                                            \
    X(PFNGLUNIFORM4FPROC,             Uniform4f)                                            \
    X(PFNGLUNIFORM1IPROC,             Uniform1i)                                            \
    X(PFNGLUNIFORM3FVPROC,            Uniform3fv)                                           \
    X(PFNGLUNIFORM4FVPROC,            Uniform4fv)                                           \
    X(PFNGLUNIFORM1FVPROC,            Uniform1fv)                                           \
    X(PFNGLUNIFORMMATRIX3FVPROC,      UniformMatrix3fv)                                     \
    X(PFNGLUNIFORMMATRIX4FVPROC,      UniformMatrix4fv)                                     \
    /* buffers */                                                                           \
    X(PFNGLGENBUFFERSPROC,            GenBuffers)                                           \
    X(PFNGLDELETEBUFFERSPROC,         DeleteBuffers)                                        \
    X(PFNGLBINDBUFFERPROC,            BindBuffer)                                           \
    X(PFNGLBUFFERDATAPROC,            BufferData)                                           \
    X(PFNGLBUFFERSUBDATAPROC,         BufferSubData)                                        \
    /* vertex arrays */                                                                     \
    X(PFNGLGENVERTEXARRAYSPROC,       GenVertexArrays)                                      \
    X(PFNGLDELETEVERTEXARRAYSPROC,    DeleteVertexArrays)                                   \
    X(PFNGLBINDVERTEXARRAYPROC,       BindVertexArray)                                      \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray)                            \
    X(PFNGLVERTEXATTRIBPOINTERPROC,   VertexAttribPointer)                                  \
    X(PFNGLVERTEXATTRIBDIVISORPROC,   VertexAttribDivisor)                                  \
    /* drawing */                                                                           \
    X(PFNGLDRAWARRAYSPROC,            DrawArrays)                                           \
    X(PFNGLDRAWELEMENTSPROC,          DrawElements)                                         \
    X(PFNGLDRAWARRAYSINSTANCEDPROC,   DrawArraysInstanced)                                  \
    /* textures */                                                                          \
    X(PFNGLGENTEXTURESPROC,           GenTextures)                                          \
    X(PFNGLDELETETEXTURESPROC,        DeleteTextures)                                       \
    X(PFNGLBINDTEXTUREPROC,           BindTexture)                                          \
    X(PFNGLTEXIMAGE2DPROC,            TexImage2D)                                           \
    X(PFNGLTEXPARAMETERIPROC,         TexParameteri)                                        \
    X(PFNGLTEXPARAMETERFVPROC,        TexParameterfv)                                       \
    X(PFNGLACTIVETEXTUREPROC,         ActiveTexture)                                        \
    X(PFNGLGENERATEMIPMAPPROC,        GenerateMipmap)                                       \
    X(PFNGLPIXELSTOREIPROC,           PixelStorei)                                          \
    /* framebuffers */                                                                      \
    X(PFNGLGENFRAMEBUFFERSPROC,       GenFramebuffers)                                      \
    X(PFNGLDELETEFRAMEBUFFERSPROC,    DeleteFramebuffers)                                   \
    X(PFNGLBINDFRAMEBUFFERPROC,       BindFramebuffer)                                      \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC,  FramebufferTexture2D)                                 \
    X(PFNGLGENRENDERBUFFERSPROC,      GenRenderbuffers)                                     \
    X(PFNGLDELETERENDERBUFFERSPROC,   DeleteRenderbuffers)                                  \
    X(PFNGLBINDRENDERBUFFERPROC,      BindRenderbuffer)                                     \
    X(PFNGLRENDERBUFFERSTORAGEPROC,   RenderbufferStorage)                                  \
    X(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, RenderbufferStorageMultisample)              \
    X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, FramebufferRenderbuffer)                            \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, CheckFramebufferStatus)                              \
    X(PFNGLBLITFRAMEBUFFERPROC,       BlitFramebuffer)                                      \
    X(PFNGLREADBUFFERPROC,            ReadBuffer)                                           \
    X(PFNGLDRAWBUFFERSPROC,           DrawBuffers)                                          \
    /* state */                                                                             \
    X(PFNGLENABLEPROC,                Enable)                                               \
    X(PFNGLDISABLEPROC,               Disable)                                              \
    X(PFNGLDEPTHFUNCPROC,             DepthFunc)                                            \
    X(PFNGLDEPTHMASKPROC,             DepthMask)                                            \
    X(PFNGLBLENDFUNCPROC,             BlendFunc)                                            \
    X(PFNGLBLENDFUNCSEPARATEPROC,     BlendFuncSeparate)                                    \
    X(PFNGLBLENDEQUATIONPROC,         BlendEquation)                                        \
    X(PFNGLVIEWPORTPROC,              Viewport)                                             \
    X(PFNGLCLEARCOLORPROC,            ClearColor)                                           \
    X(PFNGLCLEARPROC,                 Clear)                                                \
    X(PFNGLCULLFACEPROC,              CullFace)                                             \
    X(PFNGLFRONTFACEPROC,             FrontFace)                                            \
    X(PFNGLPOLYGONMODEPROC,           PolygonMode)                                          \
    X(PFNGLGETINTEGERVPROC,           GetIntegerv)                                          \
    X(PFNGLGETFLOATVPROC,             GetFloatv)                                            \
    X(PFNGLGETSTRINGPROC,             GetString)                                            \
    X(PFNGLGETERRORPROC,              GetError)

#define LIX_GL_DECLARE_PROC(type, name) extern type name;
LIX_GL_PROC_LIST(LIX_GL_DECLARE_PROC)
#undef LIX_GL_DECLARE_PROC

} // namespace lix::gl
