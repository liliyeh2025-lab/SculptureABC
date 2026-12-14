// SculptureABC - SPDX-License-Identifier: GPL-3.0-or-later
#include "render/GLCompat.h"

#include <cstdlib>
#include <cstring>
#include <vector>

namespace sculpture {

namespace {

#ifdef __EMSCRIPTEN__
// Reading a buffer back: OpenGL ES has no glGetBufferSubData, so upstream's ES path maps the buffer for reading.
// WebGL2 can't map for reading (Emscripten's emulated glMapBufferRange is write-only) but has getBufferSubData:
// a read mapping becomes a copy into memory of our own, freed on unmap.
using PFN_Map = void*(SF_GLAPI*)(GLenum, GLintptr, GLsizeiptr, GLbitfield);
using PFN_Unmap = GLboolean(SF_GLAPI*)(GLenum);
using PFN_GetSub = void(SF_GLAPI*)(GLenum, GLintptr, GLsizeiptr, void*);
constexpr GLbitfield kMapRead = 0x0001;
gl::ProcLoader gLoader = nullptr;
PFN_Map gMap = nullptr;
PFN_Unmap gUnmap = nullptr;
PFN_GetSub gGetSub = nullptr;
std::vector<unsigned char> gReadCopy;
bool gReading = false;

void* SF_GLAPI mapBufferRange(GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access) {
    if ((access & kMapRead) && gGetSub) {
        gReadCopy.resize(size_t(length));
        gGetSub(target, offset, length, gReadCopy.data());
        gReading = true;
        return gReadCopy.data();
    }
    return gMap ? gMap(target, offset, length, access) : nullptr;
}
GLboolean SF_GLAPI unmapBuffer(GLenum target) {
    if (gReading) {
        gReading = false;
        std::vector<unsigned char>().swap(gReadCopy);
        return 1;
    }
    return gUnmap ? gUnmap(target) : 0;
}
gl::GenericProc loadWeb(const char* name) {
    if (!std::strcmp(name, "glMapBufferRange")) return reinterpret_cast<gl::GenericProc>(&mapBufferRange);
    if (!std::strcmp(name, "glUnmapBuffer")) return reinterpret_cast<gl::GenericProc>(&unmapBuffer);
    return gLoader(name);
}
#endif

} // namespace

// Upstream's renderer carries an OpenGL ES 3.0 tier of its own (render/GL.h es30Tier: buffer textures as 2D textures,
// base-vertex draws re-pointed, geometry shaders and gl_PrimitiveID left out). WebGL2 reports "OpenGL ES 3.0", which
// picks that tier by itself; an ES 3.2 driver (the Windows development build) is asked for it, so both draw the same.
const char* loadUpstreamGL(gl::ProcLoader loader, bool es) {
#ifdef _WIN32
    if (es) _putenv_s("SF_GLES_LEVEL", "300");
#else
    if (es) setenv("SF_GLES_LEVEL", "300", 1);
#endif
#ifdef __EMSCRIPTEN__
    gLoader = loader;
    gMap = reinterpret_cast<PFN_Map>(loader("glMapBufferRange"));
    gUnmap = reinterpret_cast<PFN_Unmap>(loader("glUnmapBuffer"));
    gGetSub = reinterpret_cast<PFN_GetSub>(loader("glGetBufferSubData"));
    return gl::load(&loadWeb);
#else
    return gl::load(loader);
#endif
}

} // namespace sculpture
