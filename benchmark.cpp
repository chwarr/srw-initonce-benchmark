#define PICOBENCH_IMPLEMENT_WITH_MAIN

#include <windows.h>
#include <picobench/picobench.hpp>
#include <wil/resource.h>

#include <stdio.h>

static void io_via_callback(picobench::state& s)
{
    wil::unique_threadpool_work w{
        CreateThreadpoolWork(
            [](PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK)
            {
                fprintf(stdout, ".");
            },
            nullptr,
            nullptr) };

    fprintf(stdout, "\n");

    for (picobench::iterate _ : s)
    {
        SubmitThreadpoolWork(w.get());
    }

    fprintf(stdout, "\n");
}

PICOBENCH(io_via_callback);
