cmake_minimum_required(VERSION 4.0)
project(simulator)

set(CMAKE_CXX_STANDARD 23)

# VENDORED LIBS
add_library(imgui STATIC
	imgui/imgui.cpp
	imgui/imgui_demo.cpp
	imgui/imgui_draw.cpp
	imgui/imgui_tables.cpp
	imgui/imgui_widgets.cpp)
target_include_directories(imgui INTERFACE imgui)

add_library(sokol STATIC
	sokol/sokol.cxx
	sokol/sokol_app.h
	sokol/sokol_audio.h
	sokol/sokol_gfx.h
	sokol/sokol_glue.h
	sokol/sokol_log.h)
if(LINUX)
	set(THREADS_PREFER_PTHREAD_FLAG ON)
	find_package(Threads REQUIRED)
	find_package(X11 REQUIRED)
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(PULSEAUDIO REQUIRED IMPORTED_TARGET
		libpulse libpulse-simple)
	target_link_libraries(sokol INTERFACE
		X11::X11
		X11::Xi
		X11::Xcursor
		PkgConfig::PULSEAUDIO
		dl
		m)
	if (DESKTOP_USE_VULKAN)
		find_package(Vulkan REQUIRED)
		target_link_libraries(sokol INTERFACE
			Vulkan::Vulkan)
		target_compile_definitions(sokol PUBLIC DESKTOP_USE_VULKAN=1)
	else()
		find_package(OpenGL REQUIRED)
		target_link_libraries(sokol INTERFACE
			OpenGL::OpenGL
			OpenGL::EGL)
	endif()
	target_link_libraries(sokol PUBLIC Threads::Threads)
endif()
if(MSVC)
	find_package(Vulkan REQUIRED)
	target_link_libraries(sokol PUBLIC
		Vulkan::Vulkan
		Vulkan::Headers)
endif()
target_include_directories(sokol INTERFACE sokol)
target_link_libraries(sokol PUBLIC imgui)
if (EMSCRIPTEN)
	target_link_options(sokol PRIVATE
		-sMAX_WEBGL_VERSION=2
		-sMIN_WEBGL_VERSION=2
	)
endif()

add_subdirectory(lua)

add_library(sol2 INTERFACE)
target_include_directories(sol2 BEFORE INTERFACE
	${CMAKE_CURRENT_SOURCE_DIR}/sol2/include)
target_link_libraries(sol2 INTERFACE lua)
add_library(sol2::sol2 ALIAS sol2)
target_compile_definitions(sol2 INTERFACE SOL_USING_CXX_LUA=0)

# ENGINE LIBS
add_library(core STATIC
	core/core.cxx
	core/vec2.cxx
	core/vec3.cxx
	core/vec4.cxx
	core/mat2.cxx
	core/mat3.cxx
	core/mat4.cxx
)
target_include_directories(core INTERFACE core)

target_link_libraries(imgui PUBLIC core)

add_library(render STATIC
	render/render.cxx)
target_link_libraries(render PUBLIC core)
target_link_libraries(render PUBLIC sokol)
target_include_directories(render INTERFACE render)

add_library(input STATIC
	input/input.cxx)
target_link_libraries(input PUBLIC core)
target_link_libraries(input PUBLIC sokol)
target_include_directories(input INTERFACE input)

add_library(fileaccess STATIC
	fileaccess/fileaccess.cxx)
target_include_directories(fileaccess INTERFACE fileaccess)

add_library(audio STATIC
	audio/audio.cxx
	audio/channel.cxx
	audio/oscillators.cxx
	audio/mixer.cxx
	audio/pause.cxx
	audio/volume.cxx
	audio/playback.cxx
	audio/pan.cxx
	audio/compressor.cxx)
target_link_libraries(audio PUBLIC core)
target_link_libraries(audio PUBLIC sokol)
target_include_directories(audio INTERFACE audio)

add_library(entity STATIC
	entity/entity.cxx)
target_include_directories(entity INTERFACE entity)

add_library(resources STATIC
	resources/resources.cxx)
target_include_directories(resources INTERFACE resources)

# GAME
add_executable(simulator
	src/main.cxx)
target_include_directories(simulator PRIVATE src)

target_link_libraries(simulator PRIVATE
	sokol
	lua
	sol2::sol2
	core
	render
	input
	fileaccess
	audio
	entity
	resources)

# SHADERGEN (sokol-shdc)
include(FetchContent)

FetchContent_Declare(
	sokol-tools-bin
	GIT_REPOSITORY https://github.com/timerunner16/sokol-tools-bin.git
	GIT_TAG master
	GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(sokol-tools-bin)
include(${sokol-tools-bin_SOURCE_DIR}/sokol_shaders.cmake)

set(shadergen_sources
	src/shaders/test.glsl
	src/shaders/color.glsl
	src/shaders/flatshaded.glsl
	src/shaders/dirlight.glsl)
set(shadergen_langs glsl300es:spirv_vk)
add_library(shadergen INTERFACE)
foreach (input IN LISTS shadergen_sources)
	sokol_shader_with_reflection(${input} ${shadergen_langs})
	target_sources(shadergen PRIVATE
		${CMAKE_CURRENT_BINARY_DIR}/compile_shaders/${input}.h)
endforeach()
target_include_directories(shadergen INTERFACE
	${CMAKE_CURRENT_BINARY_DIR}/compile_shaders/src)

target_link_libraries(simulator PRIVATE shadergen)

if(EMSCRIPTEN)
	set_target_properties(simulator PROPERTIES
		OUTPUT_NAME "index"
		SUFFIX ".html"
	)
	target_link_options(simulator PRIVATE
		--shell-file ${PROJECT_SOURCE_DIR}/web/index.html)
	target_link_options(simulator PRIVATE
		-sMAX_WEBGL_VERSION=2
		-sMIN_WEBGL_VERSION=2
	)
	target_link_options(simulator PRIVATE
		-sMALLOC=emmalloc --closure=1)
endif()

if (CMAKE_C_COMPILER_ID MATCHES "Clang" AND
		NOT EMSCRIPTEN)
	target_link_options(simulator PRIVATE LINKER:-dead_strip)
endif()
