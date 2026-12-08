A few microbenchmarks attempting to compare Win32 [slim reader/writer (SRW)
locks][srw] to [one-time initialization][init-once].

The following cases are tests:

* Non-contended, initialization always happens
* Non-contended, initialization happens once
* Non-contended, already initialized before timing starts
* Contended by multiple threads, initialization happens once
  * 2- and 4-way contention
  
# Prerequisites

* Microsoft Visual C++ toolchain that supports C++20 (2022 or later, I
  think)
* CMake 3.31+
* Git
* optional: Ninja

# Building

1. Launch a Visual Studio developer shell for the architecture you want to
   test.
1. Clone this repo recursively.
   ```
   git clone --recursive https://github.com/chwarr/srw-initonce-benchmark.git
   ```
1. Create the CMake build tree. This uses Ninja as the generator. Adjust as
   you want:
   ```
   cd where-ever-you-cloned-the-repo
   mkdir build
   cmake -S . -B ./build/ -G "Ninja Multi-Config"
   ```
1. Build. Since this is a benchmark, make sure to build RelWithDebInfo (or
   Release):
   ```
   cmake --build ./build/ --config RelWithDebInfo
   ```
1. Run:
   ```
   ./build/RelWithDebInfo/benchmark.exe
   ```

# Author

G. Christopher Warrington, 2026

# License

This code is released to the public domain.

If that is not possible in your jurisdiction, you may use this code under
the [CC0 1.0 Universal Deed][cc0].

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

[cc0]: https://creativecommons.org/publicdomain/zero/1.0/
[init-once]: https://learn.microsoft.com/windows/win32/sync/one-time-initialization
[srw]: https://learn.microsoft.com/windows/win32/sync/slim-reader-writer--srw--locks
