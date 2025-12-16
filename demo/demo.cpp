#include <iostream>
#include "plugin-trace-record.h"

int main()
{
    std::cout << "version: "
        << plugin_trace_record_version();

    return 0;
}
