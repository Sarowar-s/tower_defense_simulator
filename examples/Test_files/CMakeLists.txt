cmake_minimum_required(VERSION 3.16)
project(VOIDWATCH VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VOIDWATCH_BUILD_GAME "Build the SDL3 game executable" ON)



set(_VOIDWATCH_ROOT_CANDIDATES
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/.."
  "${CMAKE_CURRENT_SOURCE_DIR}/../.."
  "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
  "$ENV{XENUI_ROOT}"
)
set(_VOIDWATCH_DETECTED_XENUI_ROOT "")
foreach(_candidate IN LISTS _VOIDWATCH_ROOT_CANDIDATES)
  if(EXISTS "${_candidate}/tools/SDL3-3.2.16/include/SDL3/SDL.h")
    get_filename_component(_VOIDWATCH_DETECTED_XENUI_ROOT "${_candidate}" ABSOLUTE)
    break()
  endif()
endforeach()
set(XENUI_ROOT "${_VOIDWATCH_DETECTED_XENUI_ROOT}" CACHE PATH
    "Root of the existing XenonUI repository (contains tools/SDL3-3.2.16)")
set(SDL3_ROOT "${XENUI_ROOT}/tools/SDL3-3.2.16" CACHE PATH "SDL3 source/build directory")
set(SDL3_TTF_ROOT "${XENUI_ROOT}/tools/SDL3_ttf-3.2.2" CACHE PATH "SDL3_ttf source/build directory")



if(VOIDWATCH_BUILD_GAME)
  find_package(SDL3 CONFIG QUIET)
  if(NOT TARGET SDL3::SDL3)

    find_path(SDL3_INCLUDE_DIR SDL3/SDL.h
      HINTS
        "${SDL3_ROOT}/include"
        "$ENV{SDL3_ROOT}/include"
      NO_DEFAULT_PATH)
    find_library(SDL3_LIBRARY NAMES SDL3 SDL3-shared SDL3-static
      HINTS
        "${SDL3_ROOT}/build"
        "${SDL3_ROOT}/lib/x64"
        "${SDL3_ROOT}/lib"
        "$ENV{SDL3_ROOT}/build"
        "$ENV{SDL3_ROOT}/lib/x64"
        "$ENV{SDL3_ROOT}/lib"
      NO_DEFAULT_PATH)
    if(NOT SDL3_INCLUDE_DIR OR NOT SDL3_LIBRARY)
      message(FATAL_ERROR
        "SDL3 was not found. Expected headers under '${SDL3_ROOT}/include' and a library under '${SDL3_ROOT}/build' or '${SDL3_ROOT}/lib/x64'. Set -DXENUI_ROOT=<your XenonUI root> or -DSDL3_ROOT=<your SDL3 folder>. For structure tests only, use -DVOIDWATCH_BUILD_GAME=OFF.")
    endif()
    add_library(SDL3::SDL3 UNKNOWN IMPORTED)
    set_target_properties(SDL3::SDL3 PROPERTIES
      IMPORTED_LOCATION "${SDL3_LIBRARY}"
      INTERFACE_INCLUDE_DIRECTORIES "${SDL3_INCLUDE_DIR}")
    message(STATUS "VOIDWATCH SDL3 headers: ${SDL3_INCLUDE_DIR}")
    message(STATUS "VOIDWATCH SDL3 library: ${SDL3_LIBRARY}")
  endif()


  find_path(SDL3_TTF_INCLUDE_DIR SDL3_ttf/SDL_ttf.h
    HINTS "${SDL3_TTF_ROOT}/include" "$ENV{SDL3_TTF_ROOT}/include"
    NO_DEFAULT_PATH)
  find_library(SDL3_TTF_LIBRARY NAMES SDL3_ttf SDL3_ttf-static
    HINTS
      "${SDL3_TTF_ROOT}/build"
      "${SDL3_TTF_ROOT}/lib/x64"
      "${SDL3_TTF_ROOT}/lib"
      "$ENV{SDL3_TTF_ROOT}/build"
      "$ENV{SDL3_TTF_ROOT}/lib/x64"
      "$ENV{SDL3_TTF_ROOT}/lib"
    NO_DEFAULT_PATH)
  if(NOT SDL3_TTF_INCLUDE_DIR OR NOT SDL3_TTF_LIBRARY)
    message(FATAL_ERROR
      "SDL3_ttf was not found. Expected headers under '${SDL3_TTF_ROOT}/include' "
      "and a library under '${SDL3_TTF_ROOT}/build' or '${SDL3_TTF_ROOT}/lib/x64'. "
      "Set -DSDL3_TTF_ROOT=<your SDL3_ttf folder>.")
  endif()

  set(APP_ICON_RC "${CMAKE_CURRENT_SOURCE_DIR}/app_icon.rc")
  set(VERSION_RC "${CMAKE_CURRENT_SOURCE_DIR}/version.rc")
  add_executable(VOIDWATCH
    windows.cpp
    systems/GameWorld.cpp
    rendering/Renderer.cpp
    third_party/xenui/Anchor.cpp
    third_party/xenui/Button.cpp
    third_party/xenui/Label.cpp
    third_party/xenui/TextRenderer.cpp
    third_party/xenui/WindowUtil.cpp
    "${APP_ICON_RC}"
    "${VERSION_RC}")
  
  set_target_properties(VOIDWATCH PROPERTIES
    OUTPUT_NAME "DeadZone"
)
  target_include_directories(VOIDWATCH PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/xenui"
    "${SDL3_TTF_INCLUDE_DIR}")
  target_link_libraries(VOIDWATCH PRIVATE SDL3::SDL3 "${SDL3_TTF_LIBRARY}")


  find_path(SDL3_IMAGE_INCLUDE_DIR SDL3_image/SDL_image.h
    HINTS "${XENUI_ROOT}/tools/SDL3_image-3.2.4/include"
          "$ENV{SDL3_IMAGE_ROOT}/include"
    NO_DEFAULT_PATH)
  find_library(SDL3_IMAGE_LIBRARY NAMES SDL3_image SDL3_image-static
    HINTS "${XENUI_ROOT}/tools/SDL3_image-3.2.4/build"
          "${XENUI_ROOT}/tools/SDL3_image-3.2.4/lib/x64"
          "${XENUI_ROOT}/tools/SDL3_image-3.2.4/lib"
          "$ENV{SDL3_IMAGE_ROOT}/build" "$ENV{SDL3_IMAGE_ROOT}/lib/x64"
          "$ENV{SDL3_IMAGE_ROOT}/lib"
    NO_DEFAULT_PATH)
  if(SDL3_IMAGE_INCLUDE_DIR AND SDL3_IMAGE_LIBRARY)
    target_include_directories(VOIDWATCH PRIVATE "${SDL3_IMAGE_INCLUDE_DIR}")
    target_link_libraries(VOIDWATCH PRIVATE "${SDL3_IMAGE_LIBRARY}")
    target_compile_definitions(VOIDWATCH PRIVATE VOIDWATCH_HAS_SDL3_IMAGE=1)
    message(STATUS "VOIDWATCH SDL3_image enabled: ${SDL3_IMAGE_LIBRARY}")
  else()
    message(WARNING "SDL3_image not found; PNG tiles will not render. Set SDL3_IMAGE_ROOT or check XenonUI tools/SDL3_image-3.2.4.")
  endif()


  add_custom_command(TARGET VOIDWATCH POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_SOURCE_DIR}/assets"
      "$<TARGET_FILE_DIR:VOIDWATCH>/assets"
    COMMENT "Copying VOIDWATCH assets beside executable"
    VERBATIM)



  if(WIN32)
    find_file(SDL3_RUNTIME_DLL SDL3.dll
      HINTS "${SDL3_ROOT}/build" "${SDL3_ROOT}/bin" "$ENV{SDL3_ROOT}/build" "$ENV{SDL3_ROOT}/bin"
      NO_DEFAULT_PATH)
    if(SDL3_RUNTIME_DLL)
      add_custom_command(TARGET VOIDWATCH POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${SDL3_RUNTIME_DLL}" "$<TARGET_FILE_DIR:VOIDWATCH>"
        COMMENT "Copying SDL3 runtime DLL beside VOIDWATCH"
        VERBATIM)
    else()
      message(STATUS "SDL3.dll was not found in the usual runtime folders; ensure it is on PATH when running VOIDWATCH.")
    endif()

    find_file(SDL3_TTF_RUNTIME_DLL SDL3_ttf.dll
      HINTS "${SDL3_TTF_ROOT}/build" "${SDL3_TTF_ROOT}/bin"
            "${SDL3_TTF_ROOT}/lib/x64" "$ENV{SDL3_TTF_ROOT}/build"
            "$ENV{SDL3_TTF_ROOT}/bin" "$ENV{SDL3_TTF_ROOT}/lib/x64"
      NO_DEFAULT_PATH)
    if(SDL3_TTF_RUNTIME_DLL)
      add_custom_command(TARGET VOIDWATCH POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${SDL3_TTF_RUNTIME_DLL}" "$<TARGET_FILE_DIR:VOIDWATCH>"
        COMMENT "Copying SDL3_ttf runtime DLL beside VOIDWATCH"
        VERBATIM)
    else()
      message(STATUS "SDL3_ttf.dll not found in the usual runtime folders; ensure it is on PATH when running VOIDWATCH.")
    endif()


    find_file(SDL3_IMAGE_RUNTIME_DLL SDL3_image.dll
    HINTS
        "${XENUI_ROOT}/tools/SDL3_image-3.2.4/build"
        "${XENUI_ROOT}/tools/SDL3_image-3.2.4/bin"
        "${XENUI_ROOT}/tools/SDL3_image-3.2.4/lib/x64"
    NO_DEFAULT_PATH
  )

  if(SDL3_IMAGE_RUNTIME_DLL)
    add_custom_command(TARGET VOIDWATCH POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL3_IMAGE_RUNTIME_DLL}"
            "$<TARGET_FILE_DIR:VOIDWATCH>/SDL3_image.dll"
        COMMENT "Copying SDL3_image.dll"
        VERBATIM
    )
  endif()

  endif()

  if(MSVC)
    target_compile_options(VOIDWATCH PRIVATE /W4 /permissive-)
  else()
    target_compile_options(VOIDWATCH PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endif()
