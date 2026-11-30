#
# Copyright (C) 2025 MD S M Sarowar Hossain
#
# Description:
# This file configures the build process for the XenUI shared library.
# It handles finding external dependencies (OpenGL, Freetype, GLM, and bundled SDL3
# libraries), defining the source files, setting target properties, and creating
# installation rules and package configuration files.
#

cmake_minimum_required(VERSION 3.10)

project(XenUI VERSION 0.9.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(Freetype REQUIRED)


find_path(
    GLM_INCLUDE_DIR
    NAMES glm/glm.hpp
 
    HINTS "${CMAKE_PREFIX_PATH}/include"
  
    PATH_SUFFIXES glm
)

if(NOT GLM_INCLUDE_DIR)
    message(FATAL_ERROR "Could not find the GLM headers (glm/glm.hpp). "
                        "Please ensure GLM is installed and provide its location "
                        "via CMAKE_PREFIX_PATH, or set GLM_INCLUDE_DIR manually.")
endif()


add_library(glm::glm INTERFACE IMPORTED)
set_target_properties(glm::glm PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${GLM_INCLUDE_DIR}"
)
message(STATUS "Found GLM headers at: ${GLM_INCLUDE_DIR}")
# --- End of Manual GLM Find ---



# 2. Locate SDL Libraries from the "tools" Folder

set(SDL3_ROOT 	 	 "${CMAKE_SOURCE_DIR}/tools/SDL3-3.2.16")
set(SDL3_TTF_ROOT 	 "${CMAKE_SOURCE_DIR}/tools/SDL3_ttf-3.2.2")
set(SDL3_IMAGE_ROOT 	 "${CMAKE_SOURCE_DIR}/tools/SDL3_image-3.2.4")



find_path(
    SDL3_INCLUDE_DIR
    NAMES SDL3/SDL.h
    HINTS "${SDL3_ROOT}/include"
)
find_library(
    SDL3_LIBRARY
    NAMES SDL3
    HINTS "${SDL3_ROOT}/lib/x64" "${SDL3_ROOT}/lib" "${SDL3_ROOT}/build"
)
find_file(
    SDL3_DLL
    NAMES SDL3.dll
    HINTS "${SDL3_ROOT}/lib/x64" "${SDL3_ROOT}/lib" "${SDL3_ROOT}/build"
)



find_path(
    SDL3_TTF_INCLUDE_DIR
    NAMES SDL3_ttf/SDL_ttf.h
    HINTS "${SDL3_TTF_ROOT}/include"
)
find_library(
    SDL3_TTF_LIBRARY
    NAMES SDL3_ttf
    HINTS "${SDL3_TTF_ROOT}/lib/x64" "${SDL3_TTF_ROOT}/lib" "${SDL3_TTF_ROOT}/build"
)
find_file(
    SDL3_TTF_DLL
    NAMES SDL3_ttf.dll
    HINTS "${SDL3_TTF_ROOT}/lib/x64" "${SDL3_TTF_ROOT}/lib" "${SDL3_TTF_ROOT}/build"
)


find_path(
    SDL3_IMAGE_INCLUDE_DIR
    NAMES SDL3_image/SDL_image.h
    HINTS "${SDL3_IMAGE_ROOT}/include"
)
find_library(
    SDL3_IMAGE_LIBRARY
    NAMES SDL3_image
    HINTS "${SDL3_IMAGE_ROOT}/lib/x64" "${SDL3_IMAGE_ROOT}/lib" "${SDL3_IMAGE_ROOT}/build"
)
find_file(
    SDL3_IMAGE_DLL
    NAMES SDL3_image.dll
    HINTS "${SDL3_IMAGE_ROOT}/lib/x64" "${SDL3_IMAGE_ROOT}/lib" "${SDL3_IMAGE_ROOT}/build"
)



if (NOT SDL3_INCLUDE_DIR OR NOT SDL3_LIBRARY)
    message(FATAL_ERROR "Could not find SDL3 in \"${SDL3_ROOT}\". Make sure the include (.h) and library (.lib) files exist.")
endif()
if (NOT SDL3_TTF_INCLUDE_DIR OR NOT SDL3_TTF_LIBRARY)
    message(FATAL_ERROR "Could not find SDL3_ttf in \"${SDL3_TTF_ROOT}\". Make sure the include (.h) and library (.lib) files exist.")
endif()
if (NOT SDL3_IMAGE_INCLUDE_DIR OR NOT SDL3_IMAGE_LIBRARY)
    message(FATAL_ERROR "Could not find SDL3_image in \"${SDL3_IMAGE_ROOT}\". Make sure the include (.h) and library (.lib) files exist.")
endif()


set(XENUI_PUBLIC_INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include")
set(XENUI_SOURCE_DIR 		 "${PROJECT_SOURCE_DIR}/src")


file(GLOB XENUI_PUBLIC_HEADERS
    "${XENUI_PUBLIC_INCLUDE_DIR}/XenUI/*.h"
)


add_library(XenUI SHARED

	${XENUI_SOURCE_DIR}/Anchor.cpp
	${XENUI_SOURCE_DIR}/Button.cpp
	${XENUI_SOURCE_DIR}/CheckBox.cpp
	${XENUI_SOURCE_DIR}/Dropdown.cpp
	${XENUI_SOURCE_DIR}/Image.cpp
	${XENUI_SOURCE_DIR}/InputBox.cpp
	${XENUI_SOURCE_DIR}/Label.cpp
	${XENUI_SOURCE_DIR}/Pager.cpp
	${XENUI_SOURCE_DIR}/RadioButton.cpp
	${XENUI_SOURCE_DIR}/ScrollView.cpp
	${XENUI_SOURCE_DIR}/Shape.cpp
	${XENUI_SOURCE_DIR}/Slider.cpp
	${XENUI_SOURCE_DIR}/Switch.cpp
	${XENUI_SOURCE_DIR}/TextRenderer.cpp
	${XENUI_SOURCE_DIR}/WindowUtil.cpp
)

set_target_properties(XenUI PROPERTIES
  
	VERSION 	${PROJECT_VERSION}
	SOVERSION 	1
	PUBLIC_HEADER "${XENUI_PUBLIC_HEADERS}"
 
	WINDOWS_EXPORT_ALL_SYMBOLS ON
)


target_include_directories(XenUI
    PUBLIC

        $<INSTALL_INTERFACE:include>

        $<BUILD_INTERFACE:${XENUI_PUBLIC_INCLUDE_DIR}>
    PRIVATE
      
        ${XENUI_SOURCE_DIR}
        ${SDL3_INCLUDE_DIR}
        ${SDL3_TTF_INCLUDE_DIR}
        ${SDL3_IMAGE_INCLUDE_DIR}
        ${FREETYPE_INCLUDE_DIRS}
        ${OpenGL_INCLUDE_DIR}
     
)

set(FALLBACK_FONT_SOURCE 	"${CMAKE_SOURCE_DIR}/third_party/dejavu-fonts-ttf-2.37/ttf/DejaVuSans.ttf")
include(GNUInstallDirs) 
set(XENUI_FONT_INSTALL_DIR 	"${CMAKE_INSTALL_DATADIR}/fonts/XenUI")
set(FALLBACK_FONT_INSTALLED_PATH "${XENUI_FONT_INSTALL_DIR}/DejaVuSans.ttf")


target_compile_definitions(XenUI PRIVATE
	"XENUI_FALLBACK_FONT_PATH=\"${FALLBACK_FONT_INSTALLED_PATH}\""
)


target_link_libraries(XenUI PRIVATE
   
	OpenGL::GL
	Freetype::Freetype
	glm::glm 
	${SDL3_LIBRARY}
	${SDL3_TTF_LIBRARY}
	${SDL3_IMAGE_LIBRARY}
)


set(OUTPUT_LIB_DIR "${CMAKE_BINARY_DIR}/lib")


add_custom_command(TARGET XenUI POST_BUILD

	COMMAND ${CMAKE_COMMAND} -E make_directory "${OUTPUT_LIB_DIR}"
  
	COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:XenUI> "${OUTPUT_LIB_DIR}"
	COMMENT "Copying XenUI library to ${OUTPUT_LIB_DIR}"
)


if(SDL3_DLL AND SDL3_TTF_DLL AND SDL3_IMAGE_DLL)
	add_custom_command(TARGET XenUI POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL3_DLL}" "${OUTPUT_LIB_DIR}"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL3_TTF_DLL}" "${OUTPUT_LIB_DIR}"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL3_IMAGE_DLL}" "${OUTPUT_LIB_DIR}"
		COMMENT "Copying SDL runtime DLLs to ${OUTPUT_LIB_DIR}"
	)
endif()



install(TARGETS XenUI
	EXPORT 			XenUITargets
	RUNTIME 		DESTINATION ${CMAKE_INSTALL_BINDIR}
	LIBRARY 		DESTINATION ${CMAKE_INSTALL_LIBDIR}
	ARCHIVE 		DESTINATION ${CMAKE_INSTALL_LIBDIR}
	PUBLIC_HEADER 	DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/XenUI
)


install(DIRECTORY ${XENUI_PUBLIC_INCLUDE_DIR}/XenUI/
	DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/XenUI
)


install(FILES "${FALLBACK_FONT_SOURCE}"
	DESTINATION "${XENUI_FONT_INSTALL_DIR}"
)


include(CMakePackageConfigHelpers)


write_basic_package_version_file(
	"${CMAKE_CURRENT_BINARY_DIR}/XenUIConfigVersion.cmake"
	VERSION 	${PROJECT_VERSION}
	COMPATIBILITY AnyNewerVersion
)


configure_package_config_file(
	"${CMAKE_CURRENT_SOURCE_DIR}/cmake/XenUIConfig.cmake.in"
	"${CMAKE_CURRENT_BINARY_DIR}/XenUIConfig.cmake"
	INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/XenUI
	PATH_VARS 		 CMAKE_INSTALL_INCLUDEDIR CMAKE_INSTALL_LIBDIR XENUI_FONT_INSTALL_DIR
)


install(FILES
	"${CMAKE_CURRENT_BINARY_DIR}/XenUIConfig.cmake"
	"${CMAKE_CURRENT_BINARY_DIR}/XenUIConfigVersion.cmake"
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/XenUI
)


install(EXPORT XenUITargets
	FILE 		XenUITargets.cmake
	NAMESPACE XenUI::
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/XenUI
)


message(STATUS "Configured XenUI Framework Library ${PROJECT_VERSION} for Windows")
message(STATUS " 	Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS " 	Install Library Dir: ${CMAKE_INSTALL_LIBDIR}")
message(STATUS " 	Install Include Dir: ${CMAKE_INSTALL_INCLUDEDIR}")
message(STATUS " 	Install Font Dir: ${XENUI_FONT_INSTALL_DIR}")
