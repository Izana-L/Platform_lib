cmake_minimum_required(VERSION 3.25)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()


# C hace falta para compilar GLFW.
project(Platform VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


option(PLATFORM_BUILD_TESTS "Compilar los tests de Platform y Platform_isolation"
       ${PROJECT_IS_TOP_LEVEL})

option(PLATFORM_BUILD_SANDBOX "Compilar Platform_Sandbox, el ejecutable con las demos"
       ${PROJECT_IS_TOP_LEVEL})

option(PLATFORM_INSTALL "Generar las reglas de install de Platform"
       ${PROJECT_IS_TOP_LEVEL})

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(Platform_warnings)

include(GNUInstallDirs)

# El código de cada sistema vive en su carpeta y aquí se elige cuál compila:
# nada de #ifdef de sistema dentro de las funciones.
if(WIN32)
  set(PLATFORM_OS windows)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(PLATFORM_OS linux)
else()
  message(FATAL_ERROR "Platform solo funciona en Windows y en Linux, no en ${CMAKE_SYSTEM_NAME}")
endif()

set(CODE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/code)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
     ${CODE_DIR}/sources/common/*.cpp
     ${CODE_DIR}/sources/glfw/*.cpp
     ${CODE_DIR}/sources/${PLATFORM_OS}/*.cpp)
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS ${CODE_DIR}/headers/*.hpp)
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
     ${CODE_DIR}/tests/Test_*.cpp
     ${CODE_DIR}/tests/${PLATFORM_OS}/Test_*.cpp)
file(GLOB_RECURSE SANDBOX_SOURCES CONFIGURE_DEPENDS ${CODE_DIR}/sandbox/*.cpp)

# Manifiesto de los .exe. Solo lo entiende el enlazador de MSVC: en Linux no hace nada.
set(PLATFORM_MANIFEST ${CMAKE_CURRENT_SOURCE_DIR}/resources/windows/utf8.manifest)

message(STATUS "CODE_DIR = ${CODE_DIR}")
message(STATUS "SOURCES  = ${SOURCES}")


# ---- Dependencias ----
# Están copiadas en lib/, con la versión fijada y recortadas a lo que hace falta para
# compilar. Para actualizar una, sustituye su carpeta y cambia aquí la versión.

# GLFW 3.5.1, sin docs, examples ni tests; de deps solo queda wayland.
set(GLFW_LIBRARY_TYPE STATIC)
set(GLFW_BUILD_DOCS OFF)
set(GLFW_BUILD_EXAMPLES OFF)
set(GLFW_BUILD_TESTS OFF)
set(GLFW_INSTALL OFF)
add_subdirectory(lib/glfw SYSTEM)

# Cabeceras de Vulkan 1.4.370 (vulkan-sdk-1.4.370.0), solo las de C.
add_library(Platform_vulkan INTERFACE)
target_include_directories(Platform_vulkan SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/vulkan/include)


add_library(Platform STATIC ${SOURCES} ${HEADERS})

add_library(Platform::Platform ALIAS Platform)

target_include_directories(Platform PUBLIC
  $<BUILD_INTERFACE:${CODE_DIR}/headers>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_include_directories(Platform PRIVATE ${CODE_DIR}/sources)

target_compile_features(Platform PUBLIC cxx_std_23)

# PRIVATE: a quien usa Platform no le llegan las cabeceras de GLFW ni las de Vulkan.
target_link_libraries(Platform PRIVATE glfw $<BUILD_INTERFACE:Platform_vulkan>)

set_target_properties(Platform PROPERTIES DEBUG_POSTFIX d)
Platform_set_warnings(Platform)

if(PLATFORM_BUILD_TESTS)
  enable_testing()

  # doctest 2.5.3, solo la cabecera. Su main se compila una vez para todos los tests.
  add_library(Platform_doctest OBJECT ${CODE_DIR}/tests/Main.cpp)
  target_include_directories(Platform_doctest SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/lib/doctest)
  Platform_set_warnings(Platform_doctest)

  foreach(test_source IN LISTS TEST_SOURCES)
    get_filename_component(test_name ${test_source} NAME_WE)
    add_executable(${test_name} ${test_source} ${PLATFORM_MANIFEST})
    target_include_directories(${test_name} PRIVATE ${CODE_DIR}/sources
                               ${CODE_DIR}/tests)
    target_link_libraries(${test_name} PRIVATE Platform Platform_doctest glfw Platform_vulkan)
    Platform_set_warnings(${test_name})
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES LABELS "unit" TIMEOUT 30)
  endforeach()

  # Comprobaciones de aislamiento que no son código C++.
  add_test(NAME Platform_no_backend_in_public_headers
           COMMAND ${CMAKE_COMMAND} -DHEADERS_DIR=${CODE_DIR}/headers -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check-no-backend.cmake)
  add_test(NAME Platform_umbrella_complete
           COMMAND ${CMAKE_COMMAND} -DHEADERS_DIR=${CODE_DIR}/headers -DUMBRELLA=Platform/Platform.hpp -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check-umbrella.cmake)
  set_tests_properties(Platform_no_backend_in_public_headers Platform_umbrella_complete PROPERTIES LABELS "isolation")

  add_library(Platform_isolation OBJECT ${CODE_DIR}/Platform_isolation/Isolation.cpp)
  target_link_libraries(Platform_isolation PRIVATE Platform)
  Platform_set_warnings(Platform_isolation)
endif()

if(PLATFORM_BUILD_SANDBOX)
  # volk 1.4.370 (vulkan-sdk-1.4.370.0), la misma versión que las cabeceras de Vulkan. Carga
  # Vulkan al ejecutar: para compilar no hace falta el SDK. La biblioteca no lo necesita.
  add_library(Platform_volk STATIC lib/volk/volk.c)
  target_include_directories(Platform_volk SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/lib/volk)
  target_link_libraries(Platform_volk PUBLIC Platform_vulkan ${CMAKE_DL_LIBS})

  add_executable(Platform_Sandbox ${SANDBOX_SOURCES} ${PLATFORM_MANIFEST})
  target_link_libraries(Platform_Sandbox PRIVATE Platform Platform_volk)
  Platform_set_warnings(Platform_Sandbox)
  # Las estructuras de Vulkan tienen muchos campos, y los que no se escriben quedan a cero.
  if(NOT MSVC)
    target_compile_options(Platform_Sandbox PRIVATE -Wno-missing-field-initializers)
  endif()
endif()

if(PLATFORM_INSTALL)
  include(CMakePackageConfigHelpers)


  # Platform es estática: quien la use instalada también tiene que enlazar GLFW, así
  # que se instala su .a / .lib. Sus cabeceras no.
  install(TARGETS Platform glfw
          EXPORT PlatformTargets
          ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
          LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
          RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})


  install(DIRECTORY ${CODE_DIR}/headers/
          DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
          FILES_MATCHING PATTERN "*.hpp")

  set(PLATFORM_CMAKE_INSTALL_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/Platform)

  install(EXPORT PlatformTargets
          NAMESPACE Platform::
          DESTINATION ${PLATFORM_CMAKE_INSTALL_DIR})

  configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/PlatformConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/PlatformConfig.cmake
    INSTALL_DESTINATION ${PLATFORM_CMAKE_INSTALL_DIR})

  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/PlatformConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)

  install(FILES
          ${CMAKE_CURRENT_BINARY_DIR}/PlatformConfig.cmake
          ${CMAKE_CURRENT_BINARY_DIR}/PlatformConfigVersion.cmake
          DESTINATION ${PLATFORM_CMAKE_INSTALL_DIR})
endif()


if(PROJECT_IS_TOP_LEVEL AND CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
  add_custom_command(
    OUTPUT ${CMAKE_SOURCE_DIR}/compile_commands.json
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/compile_commands.json ${CMAKE_SOURCE_DIR}/compile_commands.json

    DEPENDS ${CMAKE_BINARY_DIR}/compile_commands.json
    COMMENT "Copiando compile_commands.json a la raiz (clangd)"
    VERBATIM)
  add_custom_target(Platform_compile_commands ALL DEPENDS ${CMAKE_SOURCE_DIR}/compile_commands.json)
endif()
