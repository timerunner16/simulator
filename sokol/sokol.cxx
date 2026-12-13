// source file to create implementation of sokol in static library form

#ifdef __EMSCRIPTEN__
// build GLES3 on Emscripten to target WebGL2
#define SOKOL_GLES3
#else
#ifdef DESKTOP_USE_VULKAN
// build Vulkan on desktop because its cool
#define SOKOL_VULKAN
#else
// build GLES3 on desktop for web compatibility
#define SOKOL_GLES3
#endif
#endif

// implement all sokol libraries
#if defined(WIN32)
#define SOKOL_WIN32_FORCE_MAIN 1
#endif

#define SOKOL_IMPL
#include "sokol_app.h"
#include "sokol_audio.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"

#include "imgui.h"
#define SOKOL_IMGUI_IMPL
#include "sokol_imgui.h"
