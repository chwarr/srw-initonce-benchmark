// Authored by G. Christopher Warrington, 2026
//
// This code is released to the public domain.
// 
// If that is not possible in your jurisdiction, you may use this code under
// the CC0 1.0 Universal Deed
// <https://creativecommons.org/publicdomain/zero/1.0/>.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
// MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN
// NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.
//
// SPDX-License-Identifier: CC-PDM-1.0

#include <windows.h>
#include <picobench/picobench.hpp>
#include <wil/resource.h>
#include <wil/win32_helpers.h>

#include <array>
#include <atomic>
#include <barrier>
#include <latch>
#include <stdio.h>
#include <thread>

struct SRWHolder
{
    wil::srwlock lock;
    wil::unique_threadpool_work work;

    void ensure_init_exclusive()
    {
        auto g = lock.lock_exclusive();
        if (!work)
        {
            work.reset(
                CreateThreadpoolWork(
                    [](PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK)
                    {
                        fprintf(stdout, ".");
                    },
                    nullptr,
                    nullptr));
        }
    }

    void ensure_init_upgrade()
    {
        auto readGuard = lock.lock_shared();
        if (!work)
        {
            // switch to write lock
            readGuard.reset();
            auto writeGuard = lock.lock_exclusive();

            if (!work)
            {
                work.reset(
                    CreateThreadpoolWork(
                        [](PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK)
                        {
                            fprintf(stdout, ".");
                        },
                        nullptr,
                        nullptr));
            }
        }
    }

    void ensure_init_racy()
    {
        auto readGuard = lock.lock_shared();
        if (!work)
        {
            readGuard.reset(); // drop lock while doing init

            wil::unique_threadpool_work newWork{ CreateThreadpoolWork(
                [](PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK)
                {
                    fprintf(stdout, ".");
                },
                nullptr,
                nullptr) };

            auto writeGuard = lock.lock_exclusive();
            if (!work)
            {
                work = std::move(newWork);
            }
        }
    }
};

struct AtomicHolder
{
    std::atomic<void*> work{ nullptr };

    ~AtomicHolder()
    {
        wil::unique_threadpool_work ownedWork{
            static_cast<PTP_WORK>(work.load(std::memory_order_relaxed)) };
    }

    void ensure_init()
    {
        if (!work.load(std::memory_order_acquire))
        {
            wil::unique_threadpool_work newWork{ CreateThreadpoolWork(
                [](PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK)
                {
                    fprintf(stdout, ".");
                },
                nullptr,
                nullptr) };

            void* expected = nullptr;
            if (work.compare_exchange_strong(expected, newWork.get(), std::memory_order_acq_rel))
            {
                newWork.release();
            }
        }
    }
};

struct IOHolder
{
    INIT_ONCE init_once{ INIT_ONCE_STATIC_INIT };
    wil::unique_threadpool_work work;

    void ensure_init()
    {
        wil::init_once_nothrow(init_once, [this]()
        {
            work.reset(
                CreateThreadpoolWork(
                    [](PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK)
                    {
                        fprintf(stdout, ".");
                    },
                    nullptr,
                    nullptr));

            return work ? S_OK : E_OUTOFMEMORY;
        });
    }
};

static void srwlock_noncontended_exclusive_alwaysDoesWork(picobench::state& s)
{
    for (picobench::iterate _ : s)
    {
        SRWHolder h{};
        h.ensure_init_exclusive();
    }
}

static void srwlock_noncontended_upgrade_alwaysDoesWork(picobench::state& s)
{
    for (picobench::iterate _ : s)
    {
        SRWHolder h{};
        h.ensure_init_upgrade();
    }
}

static void srwlock_noncontended_racy_alwaysDoesWork(picobench::state& s)
{
    for (picobench::iterate _ : s)
    {
        SRWHolder h{};
        h.ensure_init_racy();
    }
}

static void initonce_noncontented_alwaysDoesWork(picobench::state& s)
{
    for (picobench::iterate _ : s)
    {
        IOHolder h{};
        h.ensure_init();
    }
}

static void atomic_noncontended_racy_alwaysDoesWork(picobench::state& s)
{
    for (picobench::iterate _ : s)
    {
        AtomicHolder h{};
        h.ensure_init();
    }
}

PICOBENCH_SUITE("Non-contended, always does work");
PICOBENCH(srwlock_noncontended_exclusive_alwaysDoesWork).baseline();
PICOBENCH(srwlock_noncontended_upgrade_alwaysDoesWork);
PICOBENCH(srwlock_noncontended_racy_alwaysDoesWork);
PICOBENCH(initonce_noncontented_alwaysDoesWork);
PICOBENCH(atomic_noncontended_racy_alwaysDoesWork);

static void srwlock_noncontended_exclusive_doesWorkOnce(picobench::state& s)
{
    SRWHolder h{};

    for (picobench::iterate _ : s)
    {
        h.ensure_init_exclusive();
    }
}

static void srwlock_noncontended_upgrade_doesWorkOnce(picobench::state& s)
{
    SRWHolder h{};

    for (picobench::iterate _ : s)
    {
        h.ensure_init_upgrade();
    }
}

static void srwlock_noncontended_racy_doesWorkOnce(picobench::state& s)
{
    SRWHolder h{};

    for (picobench::iterate _ : s)
    {
        h.ensure_init_racy();
    }
}

static void initonce_noncontented_doesWorkOnce(picobench::state& s)
{
    IOHolder h{};

    for (picobench::iterate _ : s)
    {
        h.ensure_init();
    }
}

static void atomic_noncontended_racy_doesWorkOnce(picobench::state& s)
{
    AtomicHolder h{};

    for (picobench::iterate _ : s)
    {
        h.ensure_init();
    }
}

PICOBENCH_SUITE("Non-contended, does work once");
PICOBENCH(srwlock_noncontended_exclusive_doesWorkOnce).baseline();
PICOBENCH(srwlock_noncontended_upgrade_doesWorkOnce);
PICOBENCH(srwlock_noncontended_racy_doesWorkOnce);
PICOBENCH(initonce_noncontented_doesWorkOnce);
PICOBENCH(atomic_noncontended_racy_doesWorkOnce);

static void srwlock_noncontended_exclusive_alreadyInitialized(picobench::state& s)
{
    SRWHolder h{};
    h.ensure_init_exclusive();

    for (picobench::iterate _ : s)
    {
        h.ensure_init_exclusive();
    }
}

static void srwlock_noncontended_upgrade_alreadyInitialized(picobench::state& s)
{
    SRWHolder h{};
    h.ensure_init_upgrade();

    for (picobench::iterate _ : s)
    {
        h.ensure_init_upgrade();
    }
}

static void srwlock_noncontended_racy_alreadyInitialized(picobench::state& s)
{
    SRWHolder h{};
    h.ensure_init_racy();

    for (picobench::iterate _ : s)
    {
        h.ensure_init_racy();
    }
}

static void initonce_noncontented_alreadyInitialized(picobench::state& s)
{
    IOHolder h{};
    h.ensure_init();

    for (picobench::iterate _ : s)
    {
        h.ensure_init();
    }
}

static void atomic_noncontended_racy_alreadyInitialized(picobench::state& s)
{
    AtomicHolder h{};
    h.ensure_init();

    for (picobench::iterate _ : s)
    {
        h.ensure_init();
    }
}

PICOBENCH_SUITE("Non-contended, already initialized");
PICOBENCH(srwlock_noncontended_exclusive_alreadyInitialized).baseline();
PICOBENCH(srwlock_noncontended_upgrade_alreadyInitialized);
PICOBENCH(srwlock_noncontended_racy_alreadyInitialized);
PICOBENCH(initonce_noncontented_alreadyInitialized);
PICOBENCH(atomic_noncontended_racy_alreadyInitialized);

template<size_t NumThreads, typename ThingToHold, typename Body>
static void contended_helper(picobench::state& s, Body&& body)
{
    ThingToHold h{};

    std::barrier start{ NumThreads + 1, [&s]() noexcept
    {
        s.start_timer();
    } };
    std::latch stop{ NumThreads + 1 };

    std::array<std::thread, NumThreads> threads;
    for (size_t i = 0; i < NumThreads; ++i)
    {
        threads[i] = std::thread{ [&s, &body, &h, &start, &stop]()
        {
            start.arrive_and_wait();

            for (size_t iter = 0; iter < s.iterations(); ++iter)
            {
                body(h);
            }

            stop.count_down();
        } };
    }

    start.arrive_and_wait(); // wait for all the threads to get started
    stop.arrive_and_wait(); // wait for all the therads to do their work
    s.stop_timer();

    for (std::thread& t : threads)
    {
        t.join();
    }
}

template<size_t NumThreads>
static void srwlock_contended_exclusive(picobench::state& s)
{
    contended_helper<NumThreads, SRWHolder>(s, [](SRWHolder& holder)
    {
        holder.ensure_init_exclusive();
    });
}

template<size_t NumThreads>
static void srwlock_contended_upgrade(picobench::state& s)
{
    contended_helper<NumThreads, SRWHolder>(s, [](SRWHolder& holder)
    {
        holder.ensure_init_upgrade();
    });
}

template<size_t NumThreads>
static void srwlock_contended_racy(picobench::state& s)
{
    contended_helper<NumThreads, SRWHolder>(s, [](SRWHolder& holder)
    {
        holder.ensure_init_racy();
    });
}

template<size_t NumThreads>
static void initonce_contented(picobench::state& s)
{
    contended_helper<NumThreads, IOHolder>(s, [](IOHolder& holder)
    {
        holder.ensure_init();
    });

    IOHolder h{};
}

template<size_t NumThreads>
static void atomic_contended_racy(picobench::state& s)
{
    contended_helper<NumThreads, AtomicHolder>(s, [](AtomicHolder& holder)
    {
        holder.ensure_init();
    });
}

static void srwlock_contended_exclusive_2(picobench::state& s)
{
    srwlock_contended_exclusive<2>(s);
}

static void srwlock_contended_upgrade_2(picobench::state& s)
{
    srwlock_contended_upgrade<2>(s);
}

static void srwlock_contended_racy_2(picobench::state& s)
{
    srwlock_contended_racy<2>(s);
}

static void initonce_contented_2(picobench::state& s)
{
    initonce_contented<2>(s);
}

static void atomic_contended_racy_2(picobench::state& s)
{
    atomic_contended_racy<2>(s);
}

PICOBENCH_SUITE("Contended-2");
PICOBENCH(srwlock_contended_exclusive_2).baseline();
PICOBENCH(srwlock_contended_upgrade_2);
PICOBENCH(srwlock_contended_racy_2);
PICOBENCH(initonce_contented_2);
PICOBENCH(atomic_contended_racy_2);

static void srwlock_contended_exclusive_4(picobench::state& s)
{
    srwlock_contended_exclusive<4>(s);
}

static void srwlock_contended_upgrade_4(picobench::state& s)
{
    srwlock_contended_upgrade<4>(s);
}

static void srwlock_contended_racy_4(picobench::state& s)
{
    srwlock_contended_racy<4>(s);
}

static void initonce_contented_4(picobench::state& s)
{
    initonce_contented<4>(s);
}

static void atomic_contended_racy_4(picobench::state& s)
{
    atomic_contended_racy<4>(s);
}

PICOBENCH_SUITE("Contended-4");
PICOBENCH(srwlock_contended_exclusive_4).baseline();
PICOBENCH(srwlock_contended_upgrade_4);
PICOBENCH(srwlock_contended_racy_4);
PICOBENCH(initonce_contented_4);
PICOBENCH(atomic_contended_racy_4);

static void srwlock_contended_exclusive_18(picobench::state& s)
{
    srwlock_contended_exclusive<18>(s);
}

static void srwlock_contended_upgrade_18(picobench::state& s)
{
    srwlock_contended_upgrade<18>(s);
}

static void srwlock_contended_racy_18(picobench::state& s)
{
    srwlock_contended_racy<18>(s);
}

static void initonce_contented_18(picobench::state& s)
{
    initonce_contented<18>(s);
}

static void atomic_contended_racy_18(picobench::state& s)
{
    atomic_contended_racy<18>(s);
}

PICOBENCH_SUITE("Contended-18");
PICOBENCH(srwlock_contended_exclusive_18).baseline();
PICOBENCH(srwlock_contended_upgrade_18);
PICOBENCH(srwlock_contended_racy_18);
PICOBENCH(initonce_contented_18);
PICOBENCH(atomic_contended_racy_18);

int main(int argc, const char* argv[])
{
    picobench::runner r;
    r.set_default_state_iterations({ 500, 1000, 10'000 });
    r.set_default_samples(5);
    r.parse_cmd_line(argc, argv);
    return r.run();
}
