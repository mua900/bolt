cmake_minimum_required(VERSION 3.25)

project(bolt VERSION "1.0.0")

option(BOLT_SHARED "Build as a shared library" OFF)

if (BOLT_SHARED)
	set(LINK_TYPE SHARED)
else()
	set(LINK_TYPE STATIC)
endif()

add_library(bolt ${LINK_TYPE}
	src/util/common.hpp
	src/util/common.cpp
	src/util/template.hpp
	src/util/hash_table.hpp
	src/util/bitset.hpp
	src/util/value.hpp
	src/util/log.hpp
	src/util/log.cpp
	src/util/io_util.hpp
	src/util/io_util.cpp
	src/util/string_util.hpp
	src/util/string_util.cpp
	src/util/math_util.hpp
	src/util/math_util.cpp
	src/util/rng.hpp
	src/util/rng.cpp
	src/util/build.hpp

	src/app/application.hpp
	src/app/application.cpp
	src/app/audio.hpp
	src/app/audio.cpp
	src/app/input.hpp
	src/app/input.cpp
	src/app/time.hpp
	src/app/ui.hpp
	src/app/ui.cpp
	src/app/text.hpp
	src/app/text.cpp
	src/app/asset.hpp
	src/app/asset.cpp
	src/app/draw.hpp
	src/app/draw.cpp
	src/app/draw_util.hpp
	src/app/draw_util.cpp
	src/app/shader.hpp
	src/app/shader.cpp
	src/app/shape.hpp
	src/app/shape.cpp
	src/app/camera.hpp
	src/app/camera.cpp
	src/app/animation.hpp
	src/app/animation.cpp
	src/app/serialize.hpp
	src/app/serialize.cpp
	src/app/vector_math.hpp
	src/app/physics.hpp
	src/app/physics.cpp
	src/app/net.hpp
	src/app/net.cpp
	src/app/action_set.hpp
	src/app/action_set.cpp
	src/app/editor.hpp
	src/app/editor.cpp
	src/app/config.hpp
	src/app/platform.hpp
	src/app/platform.cpp
	src/app/command_line.hpp
	src/app/command_line.cpp
	src/app/console.hpp
	src/app/console.cpp

	src/app/draw/mesh.hpp
	src/app/draw/group.hpp
	src/app/draw/buffer.hpp
	src/app/draw/texture.hpp
	src/app/draw/texture.cpp
	src/app/draw/light.hpp

	src/bundle/bundle_shaders.h
	src/bundle/vertex_spv.h
	src/bundle/vertex_dxil.h
	src/bundle/vertex_msl.h
	src/bundle/vertex_composition_spv.h
	src/bundle/vertex_composition_dxil.h
	src/bundle/vertex_composition_msl.h
	src/bundle/vertex_instance_spv.h
	src/bundle/vertex_instance_dxil.h
	src/bundle/vertex_instance_msl.h
	src/bundle/vertex_light_spv.h
	src/bundle/vertex_light_dxil.h
	src/bundle/vertex_light_msl.h
	src/bundle/fragment_spv.h
	src/bundle/fragment_dxil.h
	src/bundle/fragment_msl.h
	src/bundle/fragment_composition_spv.h
	src/bundle/fragment_composition_dxil.h
	src/bundle/fragment_composition_msl.h
	src/bundle/fragment_texture_spv.h
	src/bundle/fragment_texture_dxil.h
	src/bundle/fragment_texture_msl.h
	src/bundle/fragment_light_spv.h
	src/bundle/fragment_light_dxil.h
	src/bundle/fragment_light_msl.h
)

set_target_properties(
	bolt PROPERTIES
	C_STANDARD 23
	CXX_STANDARD 23

	# @todo export what's needed
	# C_VISIBILITY_PRESET hidden
	# CXX_VISIBILITY_PRESET hidden
	# VISIBILITY_INLINES_HIDDEN TRUE
)

if (BOLT_SHARED)
	set_target_properties(
		bolt PROPERTIES
		POSITION_INDEPENDENT_CODE TRUE
	    WINDOWS_EXPORT_ALL_SYMBOLS FALSE
		DEFINE_SYMBOL BOLT_DLL_EXPORT
	)

	target_compile_definitions(bolt INTERFACE BOLT_SHARED_BUILD)
endif()

target_compile_definitions(bolt PRIVATE $<$<CONFIG:Debug>:DEBUG>)

target_compile_definitions(bolt PRIVATE BOLT_LIBRARY_BUILD)

if (WIN32)
	target_link_libraries(bolt PRIVATE dxgi)
endif()

option(EXTRA_WARNINGS "Enable more compiler warnings" ON)
if (EXTRA_WARNINGS)
	if (MSVC)
		target_compile_options(bolt PRIVATE /W4)
	else()
		target_compile_options(bolt PRIVATE -Wall -Wextra -pedantic)
	endif()
endif()

option(BUILD_EXAMPLE_PROGRAMS "Build the example programs" OFF)

if (BUILD_EXAMPLE_PROGRAMS)
	if (ANDROID)
		add_library(main SHARED
			example/src/example.cpp
		)
		target_include_directories(main PRIVATE src)
		target_link_libraries(main PRIVATE bolt)
	else()
		# For multi-config generators (Visual Studio, Xcode)
		foreach(CONFIG ${CMAKE_CONFIGURATION_TYPES})
		    string(TOUPPER ${CONFIG} CONFIG_UPPER)

		    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} ${CMAKE_BINARY_DIR}/bin/${CONFIG})
		    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CONFIG_UPPER} ${CMAKE_BINARY_DIR}/lib/${CONFIG})
		    # set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CONFIG_UPPER} ${CMAKE_BINARY_DIR}/lib/${CONFIG})
		endforeach()

		add_executable(
			example
			example/src/example.cpp
		)

		add_executable(
			example_new
			example/src/example_new.cpp
		)

		add_executable(
			example_mesh
			example/src/example_mesh.cpp
		)

		add_executable(
			example_minimal
			example/src/example_minimal.cpp
		)

		add_executable(
			example_editor
			example/src/example_editor.cpp
		)

		add_executable(
			example_util
			example/src/example_util.cpp
		)

		add_executable(
			example_ui
			example/src/example_ui.cpp
		)

		add_executable(
			example_shader
			example/src/example_shader.cpp
		)

		target_include_directories(example PRIVATE src)
		target_include_directories(example_new PRIVATE src)
		target_include_directories(example_mesh PRIVATE src)
		target_include_directories(example_minimal PRIVATE src)
		target_include_directories(example_editor PRIVATE src)
		target_include_directories(example_util PRIVATE src)
		target_include_directories(example_ui PRIVATE src)
		target_include_directories(example_shader PRIVATE src)

		target_link_libraries(example PUBLIC bolt)
		target_link_libraries(example_new PUBLIC bolt)
		target_link_libraries(example_mesh PUBLIC bolt)
		target_link_libraries(example_minimal PUBLIC bolt)
		target_link_libraries(example_editor PUBLIC bolt)
		target_link_libraries(example_util PUBLIC bolt)
		target_link_libraries(example_ui PUBLIC bolt)
		target_link_libraries(example_shader PUBLIC bolt)

		set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT example)
	endif()
endif()

target_include_directories(bolt PUBLIC src/)

add_subdirectory(vendor/SDL EXCLUDE_FROM_ALL)

# SDL's helper libraries themselves depend on other libraries like libpng, zlib, freetype, harfbuzz etc.
# SDL's own configuration defaults to using system libraries if it's not targeting windows or android
# it can silently skip building support for a backend if it doesn't find required libraries on the system
# it is nice to have this explicitly under control under an option that is easier to control
option(USE_VENDORED_DEPENDENCIES "Use vendored dependencies for SDL image, ttf and mixer" ON)
if (USE_VENDORED_DEPENDENCIES)
	set(SDLIMAGE_VENDORED ON)
	set(SDLTTF_VENDORED ON)
	set(SDLMIXER_VENDORED ON)
endif()

# turn the formats you want on
# this significantly improves build times and binary size
set(SDLIMAGE_ANI  OFF)
set(SDLIMAGE_AVIF OFF)
set(SDLIMAGE_BMP  OFF)
set(SDLIMAGE_GIF  OFF)
set(SDLIMAGE_JPG  OFF)
set(SDLIMAGE_JXL  OFF)
set(SDLIMAGE_LBM  OFF)
set(SDLIMAGE_PCX  OFF)
set(SDLIMAGE_PNM  OFF)
set(SDLIMAGE_QOI  OFF)
set(SDLIMAGE_TGA  OFF)
set(SDLIMAGE_TIF  OFF)
set(SDLIMAGE_WEBP OFF)
set(SDLIMAGE_XCF  OFF)
set(SDLIMAGE_XPM  OFF)
set(SDLIMAGE_XV   OFF)
set(SDLIMAGE_PNG  ON)
set(SDLIMAGE_SVG  ON)
add_subdirectory(vendor/SDL_image EXCLUDE_FROM_ALL)

set(SDLMIXER_GME OFF)
set(SDLMIXER_MOD OFF)
set(SDLMIXER_MIDI OFF)
set(SDLMIXER_WAVPACK OFF)
set(SDLMIXER_OPUS OFF)
set(SDLMIXER_OGG ON)
set(SDLMIXER_MP3 ON)
set(SDLMIXER_FLAC ON)
add_subdirectory(vendor/SDL_mixer EXCLUDE_FROM_ALL)

add_subdirectory(vendor/SDL_ttf EXCLUDE_FROM_ALL)
add_subdirectory(vendor/SDL_net EXCLUDE_FROM_ALL)

# you can set your projects output to the same place
# this is useful in multiconfig generators that output stuff all over the place when you use this with add_subdirectory()
foreach (SDL_TARGET SDL3 SDL3_image SDL3_mixer SDL3_ttf SDL3_net)
	if (TARGET ${SDL_TARGET})
		set_target_properties(${SDL_TARGET} PROPERTIES
			RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
		)
	endif()
endforeach()

target_link_libraries(
	bolt
	PUBLIC
	SDL3::SDL3
	SDL3_image::SDL3_image
	SDL3_mixer::SDL3_mixer
	SDL3_ttf::SDL3_ttf
	SDL3_net::SDL3_net
)
