// main de doctest, común a todos los tests. Cada archivo Test_*.cpp de esta carpeta (y de la
// del sistema, como windows/) es un ejecutable que CMake registra en ctest con add_test.

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
