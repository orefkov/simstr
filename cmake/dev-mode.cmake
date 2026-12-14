include(CTest)

# Tests are added by the top-level CMakeLists (SIMSTR_BUILD_TESTS);
# do not add the tests/ directory twice and do not include cmake modules
# (folders/docs/coverage/lint/spell) that this project does not have.

option(BUILD_MCSS_DOCS "Build documentation using Doxygen and m.css" OFF)
if(BUILD_MCSS_DOCS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/docs.cmake")
  include(cmake/docs.cmake)
endif()

option(ENABLE_COVERAGE "Enable coverage support separate from CTest's" OFF)
if(ENABLE_COVERAGE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/coverage.cmake")
  include(cmake/coverage.cmake)
endif()
