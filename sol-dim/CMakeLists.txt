cmake_minimum_required(VERSION 3.21)
project(sol_dim VERSION 1.0.0 LANGUAGES CXX)
if(WIN32)
  enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SD_WERROR "Treat compiler warnings as errors" OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Test)

function(sd_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    if(SD_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(SD_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

add_library(sol_dim_core STATIC
  "src/core/Types.h"
  "src/core/RectMath.h" "src/core/RectMath.cpp"
  "src/core/ZOrderClipper.h" "src/core/ZOrderClipper.cpp"
  "src/core/RuleMatcher.h" "src/core/RuleMatcher.cpp"
  "src/core/DimColor.h" "src/core/DimColor.cpp"
  "src/core/HotkeySpec.h" "src/core/HotkeySpec.cpp"
  "src/core/SettingsStore.h" "src/core/SettingsStore.cpp"
  "src/core/WindowTracker.h" "src/core/WindowTracker.cpp"
  "src/core/PickerModel.h" "src/core/PickerModel.cpp"
  "src/core/SingleInstance.h" "src/core/SingleInstance.cpp"
)
target_include_directories(sol_dim_core PUBLIC src)
target_link_libraries(sol_dim_core PUBLIC Qt6::Core)
sd_warnings(sol_dim_core)

add_library(sol_dim_platform STATIC
  "src/platform/WindowBackend.h"
  "src/platform/StubBackend.h" "src/platform/StubBackend.cpp"
  "src/platform/BackendFactory.cpp"
  "src/platform/Win32Backend.h" "src/platform/Win32Backend.cpp"
  "src/platform/Win32OverlayImpl.h"
  "src/platform/Win32OverlayWnd.cpp" "src/platform/Win32OverlayApply.cpp"
  "src/platform/Win32Overlays.cpp" "src/platform/Win32Hotkeys.cpp"
  "src/platform/Win32Autostart.cpp"
)
target_include_directories(sol_dim_platform PUBLIC src)
target_link_libraries(sol_dim_platform PUBLIC sol_dim_core Qt6::Core)
if(WIN32)
  target_link_libraries(sol_dim_platform PRIVATE user32 gdi32 dwmapi)
endif()
sd_warnings(sol_dim_platform)

add_library(sol_dim_ui STATIC
  "src/ui/Theme.h" "src/ui/Theme.cpp"
  "src/ui/IconFactory.h" "src/ui/IconFactory.cpp"
  "src/ui/ToggleSwitch.h" "src/ui/ToggleSwitch.cpp"
  "src/ui/HotkeyEdit.h" "src/ui/HotkeyEdit.cpp"
  "src/ui/RulePickerView.h" "src/ui/RulePickerView.cpp"
  "src/ui/SettingsPopup.h" "src/ui/SettingsPopup.cpp"
  "src/ui/SettingsPopupCards.cpp" "src/ui/SettingsPopupKeys.cpp"
  "src/ui/SettingsPopupRules.cpp"
  "src/ui/SettingsPopupLogic.cpp"
  "src/ui/TrayController.h" "src/ui/TrayController.cpp"
)
target_include_directories(sol_dim_ui PUBLIC src)
target_link_libraries(sol_dim_ui PUBLIC sol_dim_core Qt6::Widgets Qt6::Gui)
sd_warnings(sol_dim_ui)

add_library(sol_dim_app STATIC
  "src/app/SolDimApp.h" "src/app/SolDimApp.cpp"
  "src/app/SolDimAppHandlers.cpp"
)
target_include_directories(sol_dim_app PUBLIC src)
target_link_libraries(sol_dim_app PUBLIC sol_dim_ui sol_dim_platform sol_dim_core)
sd_warnings(sol_dim_app)

add_executable(SolDim
  "src/app/main.cpp"
)
target_link_libraries(SolDim PRIVATE sol_dim_app sol_dim_ui sol_dim_platform
  sol_dim_core)
sd_warnings(SolDim)
if(WIN32)
  set_target_properties(SolDim PROPERTIES WIN32_EXECUTABLE TRUE)
  configure_file(resources/sol_dim.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/sol_dim.rc @ONLY)
  target_sources(SolDim PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/sol_dim.rc)
endif()

enable_testing()
add_subdirectory(tests)
