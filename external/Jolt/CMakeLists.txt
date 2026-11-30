# Jolt.cmake expects the path to the repository containing the Jolt/ source
# directory, rather than the path to Jolt itself.
set(PHYSICS_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
include("${CMAKE_CURRENT_SOURCE_DIR}/Jolt.cmake")
