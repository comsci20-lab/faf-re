# What `test replays` does with the python3 that comes first in PATH and cannot unpack zstd: it fetches the package that
# can, and only the very file whose digest is in the list. on-each-system.cmake runs it with the older Python that each
# system has, because a package differs for each system and version.
#
#   cmake -DWORK=<a folder to write in> -P tests/launch/old-python.cmake
cmake_minimum_required(VERSION 3.25)

get_filename_component(SCFA_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(SCFA_COMMAND scfa)
set(SCFA_COMMAND_LINE "${SCFA_COMMAND} test replays")
cmake_host_system_information(RESULT arch QUERY OS_PLATFORM)
string(TOLOWER "${CMAKE_HOST_SYSTEM_NAME}" system)
string(REPLACE "darwin" "macos" system "${system}")
set(SCFA_HOST "${system}-x64")
if(arch MATCHES "^(aarch64|arm64|ARM64)$")
  set(SCFA_HOST "${system}-arm64")
endif()
include("${SCFA_ROOT}/cmake/ScfaGlob.cmake")
include("${SCFA_ROOT}/cmake/launch/steps.cmake")
include("${SCFA_ROOT}/cmake/launch/systems/${system}.cmake")
include("${SCFA_ROOT}/cmake/launch/replays.cmake")

# Some Pythons have the package from their system, as that of GitHub's Ubuntu, and nothing would be fetched. This one
# stands before it. What is fetched stands before this one, as before all places of the user.
file(WRITE "${WORK}/without/zstandard.py" "raise ImportError('left out by tests/launch/old-python.cmake')\n")
cmake_path(NATIVE_PATH WORK without)
set(ENV{PYTHONPATH} "${without}/without")

_scfa_replays_python()
get_property(places GLOBAL PROPERTY SCFA_REPLAYS_PYTHONPATH)
set(ENV{PYTHONPATH} "${places}")
scfa_program(python3 python)
set(tools "${SCFA_ROOT}/tools/replay-parity")
set(tools_of_the_run "/tmp/python/zstandard-")
execute_process(COMMAND "${python}" -B -c "import sys
sys.path.insert(0, r'${tools}')
import replayfile, zstandard
if '${tools_of_the_run}' not in zstandard.__file__.replace(chr(92), '/'):
    sys.exit('not the package that was fetched: ' + zstandard.__file__)
print('%d.%d unpacks' % sys.version_info[:2], replayfile.zstd_decompress(bytes.fromhex('28b52ffd200f79000061207265636f726465642067616d65')).decode())"
  COMMAND_ERROR_IS_FATAL ANY)

# One digit of each digest is another one.
file(READ "${SCFA_ROOT}/cmake/launch/replays/requirements.txt" pins)
string(REGEX REPLACE "sha256:[0-9a-e]" "sha256:f" pins "${pins}")
file(WRITE "${WORK}/wrong.txt" "${pins}")
file(MAKE_DIRECTORY "${WORK}/wrong")
execute_process(COMMAND "${python}" -c "import sys; print(sys.executable)" OUTPUT_VARIABLE path
  OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
file(TO_CMAKE_PATH "${path}" path)
scfa_install_packages(status "${WORK}/wrong" "${path}" "${WORK}/wrong.txt")
file(GLOB there "${WORK}/wrong/zstandard*") # uv leaves its own .lock
if(status EQUAL 0 OR there)
  message(FATAL_ERROR "a file with a wrong digest was installed: ${there}")
endif()
message("a wrong digest is refused")
