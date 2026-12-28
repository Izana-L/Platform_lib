
cmake_minimum_required(VERSION 3.25)

if(NOT HEADERS_DIR OR NOT IS_DIRECTORY "${HEADERS_DIR}")
  message(FATAL_ERROR "check-no-backend: HEADERS_DIR no es una carpeta:
          '${HEADERS_DIR}'")
endif()

# Solo se miran los #include: los comentarios sí pueden nombrar GLFW, Vulkan o Windows.
file(GLOB_RECURSE headers "${HEADERS_DIR}/*")
set(found "")
foreach(header IN LISTS headers)
  file(STRINGS "${header}" lines REGEX
       "^[ \t]*#[ \t]*include[ \t]*[<\"]([Gg][Ll][Ff][Ww]/|[Ww][Ii][Nn][Dd][Oo][Ww][Ss]\\.h|[Vv][Uu][Ll][Kk][Aa][Nn]/|volk)")
  foreach(line IN LISTS lines)
    file(RELATIVE_PATH relative "${HEADERS_DIR}" "${header}")
    string(STRIP "${line}" line)
    string(APPEND found "  ${relative}: ${line}\n")
  endforeach()
endforeach()

if(found)
  message(FATAL_ERROR "Los headers publicos incluyen GLFW, windows.h o Vulkan:\n${found}")
endif()
message(STATUS "check-no-backend: ningun header publico incluye GLFW, windows.h ni Vulkan")
