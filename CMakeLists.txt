# Authored by G. Christopher Warrington, 2026
#
# This code is released to the public domain.
# 
# If that is not possible in your jurisdiction, you may use this code under
# the CC0 1.0 Universal Deed
# <https://creativecommons.org/publicdomain/zero/1.0/>.
# 
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
# THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
# IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
# CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
#
# SPDX-License-Identifier: CC-PDM-1.0

cmake_minimum_required (VERSION 3.31)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("benchmark")

# Add third party libraries

add_subdirectory(third_party/picobench SYSTEM)

# WIL's CMakeLists.txt isn't friendly to just using it as an INTERFACE
# library, so turn off things that we don't need.
set(WIL_BUILD_PACKAGING OFF CACHE BOOL "Sets option to build the packaging")
set(WIL_BUILD_TESTS OFF CACHE BOOL "Sets option to build the unit tests")
add_subdirectory(third_party/wil SYSTEM)

# The benchmark executable
add_executable (benchmark "benchmark.cpp" )
target_compile_definitions(benchmark PRIVATE NOMINMAX PICOBENCH_IMPLEMENT WIN32_LEAN_AND_MEAN)
target_link_libraries(benchmark picobench::picobench WIL::WIL)
