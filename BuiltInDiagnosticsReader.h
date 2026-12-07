#pragma once

#include "ThermalrightSystemMetrics.h"

class BuiltInDiagnosticsReader
{
public:
    BuiltInDiagnosticsReader();
    ~BuiltInDiagnosticsReader();

    BuiltInDiagnosticsReader(const BuiltInDiagnosticsReader&) = delete;
    BuiltInDiagnosticsReader& operator=(const BuiltInDiagnosticsReader&) = delete;

    bool TryRead(ThermalrightSystemMetrics& metrics);

private:
    struct Impl;
    Impl* impl;
};
