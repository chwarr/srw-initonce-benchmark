// benchmark.cpp : Defines the entry point for the application.
//

#include "benchmark.h"

#include <windows.h>
#include <picobench/picobench.hpp>
#include <wil/resource.h>

#include <stdio.h>

int main()
{
    wil::unique_threadpool_work w{
        CreateThreadpoolWork(
            [](PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK)
            {
                fprintf(stdout, "Callback!\n");
            },
            nullptr,
            nullptr)};

    SubmitThreadpoolWork(w.get());
    system("PAUSE");

    return 0;
}
