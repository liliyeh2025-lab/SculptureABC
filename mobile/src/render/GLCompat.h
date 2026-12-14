// SculptureABC - SPDX-License-Identifier: GPL-3.0-or-later
// Loads upstream's GL function table (render/GL.h) in its OpenGL ES 3.0 tier on GLES / WebGL2 contexts.
#pragma once

#include "render/GL.h"

namespace sculpture {

const char* loadUpstreamGL(gl::ProcLoader loader, bool es);

} // namespace sculpture
