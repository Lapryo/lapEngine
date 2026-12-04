cmake_minimum_required(VERSION 3.28)
project(lapEngine LANGUAGES C CXX)

include(cmake/config.cmake)
include(cmake/options.cmake)
include(cmake/validation.cmake)
include(cmake/dependencies.cmake)
include(cmake/features.cmake)

fetch_dependencies()
include(cmake/build.cmake)
