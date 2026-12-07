#include <windows.h>
#include <picobench/picobench.hpp>
#include <wil/resource.h>
#include <wil/win32_helpers.h>

#include <stdio.h>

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
            readGuard.release();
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

            return S_OK;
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
        h.ensure_init_exclusive();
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

PICOBENCH_SUITE("Non-contended, does work");
PICOBENCH(srwlock_noncontended_exclusive_alwaysDoesWork).baseline();
PICOBENCH(srwlock_noncontended_upgrade_alwaysDoesWork);
PICOBENCH(initonce_noncontented_alwaysDoesWork);

int main(int argc, const char* argv[])
{
    picobench::runner r;
    r.set_default_state_iterations({ 500, 1000, 10'000 });
    r.set_default_samples(5);
    r.parse_cmd_line(argc, argv);
    return r.run();
}