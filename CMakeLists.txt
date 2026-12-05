cmake_minimum_required(VERSION 3.28)
project(lapEngine LANGUAGES C CXX)

function(header text)
    message("===== [${text}] =====")
endfunction()

header("CONFIGURING LAPENGINE")
include(cmake/config.cmake)
header("CONFIGURING OPTIONS")
include(cmake/options.cmake)
header("VALIDATING OPTIONS")
include(cmake/validation.cmake)
include(cmake/dependencies.cmake)
header("CONFIGURING FEATURES")
include(cmake/features.cmake)

header("DOWNLOADING DEPENDENCIES")
fetch_dependencies()

header("BUILDING LAPENGINE")
include(cmake/build.cmake)
header("COMPLETE")