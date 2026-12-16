include_guard()

set(GIT_BUILD_BRANCH "")
set(GIT_COMMIT_HASH "")

find_package(Git)
if(NOT Git_FOUND)
    message(WARNING "Git not found. Git branch and commit hash will be empty.")
    return()
endif()

# A Docker build of a submodule can copy the .git pointer without the
# superproject's Git metadata. The version can still be built in that case.
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
    return()
endif()

execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    RESULT_VARIABLE git_result
    OUTPUT_STRIP_TRAILING_WHITESPACE
    OUTPUT_VARIABLE GIT_COMMIT_HASH
    ERROR_QUIET
)
if(NOT git_result STREQUAL "0")
    set(GIT_COMMIT_HASH "")
    message(STATUS "Git metadata unavailable. Git branch and commit hash will be empty.")
    return()
endif()

execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse --abbrev-ref HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_STRIP_TRAILING_WHITESPACE
    OUTPUT_VARIABLE GIT_BUILD_BRANCH
    ERROR_QUIET
)

message(STATUS "Git branch: ${GIT_BUILD_BRANCH}")
message(STATUS "Git commit hash: ${GIT_COMMIT_HASH}")
