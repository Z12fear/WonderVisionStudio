#include "BuiltInDiagnosticsReader.h"

#define NOMINMAX
#include <windows.h>
#include <wbemidl.h>
#include <oleauto.h>
#include <pdh.h>
#include <pdhmsg.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cwctype>
#include <string>
#include <vector>

namespace
{
    using NvmlReturn = int;
    using NvmlDevice = void*;

    struct NvmlUtilization
    {
        unsigned int gpu;
        unsigned int memory;
    };

    struct NvmlMemoryInfo
    {
        unsigned long long total;
        unsigned long long free;
        unsigned long long used;
    };

    using NvmlInit = NvmlReturn (__cdecl*)();
    using NvmlShutdown = NvmlReturn (__cdecl*)();
    using NvmlDeviceGetCount = NvmlReturn (__cdecl*)(unsigned int*);
    using NvmlDeviceGetHandleByIndex = NvmlReturn (__cdecl*)(unsigned int, NvmlDevice*);
    using NvmlDeviceGetTemperature = NvmlReturn (__cdecl*)(NvmlDevice, unsigned int, unsigned int*);
    using NvmlDeviceGetUtilizationRates = NvmlReturn (__cdecl*)(NvmlDevice, NvmlUtilization*);
    using NvmlDeviceGetMemoryInfo = NvmlReturn (__cdecl*)(NvmlDevice, NvmlMemoryInfo*);

    uint64_t FileTimeValue(const FILETIME& value)
    {
        ULARGE_INTEGER result{};
        result.LowPart = value.dwLowDateTime;
        result.HighPart = value.dwHighDateTime;
        return result.QuadPart;
    }

    std::wstring Lower(std::wstring value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](wchar_t character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
        return value;
    }
}

struct BuiltInDiagnosticsReader::Impl
{
    bool com_initialized = false;
    IWbemLocator* wmi_locator = nullptr;
    IWbemServices* wmi_services = nullptr;
    bool wmi_attempted = false;
    std::chrono::steady_clock::time_point cpu_temp_last_attempt{};
    bool cpu_temp_cache_ready = false;
    bool cpu_temp_last_valid = false;
    int cpu_temp_last_value = 0;

    FILETIME previous_idle{};
    FILETIME previous_kernel{};
    FILETIME previous_user{};
    bool has_cpu_sample = false;

    HMODULE nvml_module = nullptr;
    NvmlShutdown nvml_shutdown = nullptr;
    NvmlDeviceGetCount nvml_get_count = nullptr;
    NvmlDeviceGetHandleByIndex nvml_get_device = nullptr;
    NvmlDeviceGetTemperature nvml_get_temperature = nullptr;
    NvmlDeviceGetUtilizationRates nvml_get_utilization = nullptr;
    NvmlDeviceGetMemoryInfo nvml_get_memory_info = nullptr;
    bool nvml_initialized = false;
    PDH_HQUERY gpu_query = nullptr;
    PDH_HCOUNTER gpu_utilization_counter = nullptr;

    Impl()
    {
        const HRESULT com_result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        com_initialized = SUCCEEDED(com_result);
        InitializeNvml();
    }

    ~Impl()
    {
        if(nvml_initialized && nvml_shutdown) nvml_shutdown();
        if(nvml_module) FreeLibrary(nvml_module);
        if(gpu_query) PdhCloseQuery(gpu_query);
        if(wmi_services) wmi_services->Release();
        if(wmi_locator) wmi_locator->Release();
        if(com_initialized) CoUninitialize();
    }

    void InitializeWmi()
    {
        if(wmi_attempted) return;
        wmi_attempted = true;
        if(!com_initialized) return;

        HRESULT result = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
            IID_IWbemLocator, reinterpret_cast<void**>(&wmi_locator));
        if(FAILED(result)) return;

        BSTR name_space = SysAllocString(L"ROOT\\WMI");
        if(!name_space) return;
        result = wmi_locator->ConnectServer(name_space, nullptr, nullptr, nullptr, 0, nullptr, nullptr, &wmi_services);
        SysFreeString(name_space);
        if(FAILED(result))
        {
            if(wmi_services) { wmi_services->Release(); wmi_services = nullptr; }
            return;
        }

        result = CoSetProxyBlanket(wmi_services, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
            RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
        if(FAILED(result))
        {
            wmi_services->Release();
            wmi_services = nullptr;
        }
    }

    bool ReadCpuTemperature(int& temperature_c)
    {
        const auto now = std::chrono::steady_clock::now();
        if(cpu_temp_cache_ready && now - cpu_temp_last_attempt < std::chrono::seconds(5))
        {
            if(cpu_temp_last_valid) temperature_c = cpu_temp_last_value;
            return cpu_temp_last_valid;
        }
        cpu_temp_cache_ready = true;
        cpu_temp_last_attempt = now;
        cpu_temp_last_valid = false;
        InitializeWmi();
        if(!wmi_services) return false;

        BSTR language = SysAllocString(L"WQL");
        BSTR query = SysAllocString(L"SELECT CurrentTemperature, InstanceName FROM MSAcpi_ThermalZoneTemperature");
        if(!language || !query)
        {
            if(language) SysFreeString(language);
            if(query) SysFreeString(query);
            return false;
        }

        IEnumWbemClassObject* enumerator = nullptr;
        const HRESULT query_result = wmi_services->ExecQuery(language, query,
            WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &enumerator);
        SysFreeString(language);
        SysFreeString(query);
        if(FAILED(query_result) || !enumerator)
        {
            if(enumerator) enumerator->Release();
            return false;
        }

        bool found_cpu_temperature = false;
        for(;;)
        {
            IWbemClassObject* item = nullptr;
            ULONG returned = 0;
            const HRESULT next_result = enumerator->Next(250, 1, &item, &returned);
            if(FAILED(next_result) || returned == 0 || !item) break;

            VARIANT instance_name;
            VariantInit(&instance_name);
            VARIANT raw_temperature;
            VariantInit(&raw_temperature);
            const HRESULT name_result = item->Get(L"InstanceName", 0, &instance_name, nullptr, nullptr);
            const HRESULT temp_result = item->Get(L"CurrentTemperature", 0, &raw_temperature, nullptr, nullptr);

            bool is_cpu_zone = false;
            if(SUCCEEDED(name_result) && instance_name.vt == VT_BSTR && instance_name.bstrVal)
            {
                const std::wstring name = Lower(instance_name.bstrVal);
                is_cpu_zone = name.find(L"cpu") != std::wstring::npos
                    || name.find(L"processor") != std::wstring::npos;
            }

            if(is_cpu_zone && SUCCEEDED(temp_result))
            {
                VARIANT numeric_temperature;
                VariantInit(&numeric_temperature);
                if(SUCCEEDED(VariantChangeType(&numeric_temperature, &raw_temperature, 0, VT_R8)))
                {
                    const double celsius = numeric_temperature.dblVal / 10.0 - 273.15;
                    if(celsius >= -10.0 && celsius <= 150.0)
                    {
                        temperature_c = static_cast<int>(celsius + 0.5);
                        found_cpu_temperature = true;
                    }
                }
                VariantClear(&numeric_temperature);
            }

            VariantClear(&instance_name);
            VariantClear(&raw_temperature);
            item->Release();
            if(found_cpu_temperature) break;
        }
        enumerator->Release();
        cpu_temp_last_valid = found_cpu_temperature;
        if(found_cpu_temperature) cpu_temp_last_value = temperature_c;
        return found_cpu_temperature;
    }

    void InitializeNvml()
    {
        nvml_module = LoadLibraryExW(L"nvml.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!nvml_module) return;

        const auto init = reinterpret_cast<NvmlInit>(GetProcAddress(nvml_module, "nvmlInit_v2"));
        nvml_shutdown = reinterpret_cast<NvmlShutdown>(GetProcAddress(nvml_module, "nvmlShutdown"));
        nvml_get_count = reinterpret_cast<NvmlDeviceGetCount>(GetProcAddress(nvml_module, "nvmlDeviceGetCount_v2"));
        nvml_get_device = reinterpret_cast<NvmlDeviceGetHandleByIndex>(GetProcAddress(nvml_module, "nvmlDeviceGetHandleByIndex_v2"));
        nvml_get_temperature = reinterpret_cast<NvmlDeviceGetTemperature>(GetProcAddress(nvml_module, "nvmlDeviceGetTemperature"));
        nvml_get_utilization = reinterpret_cast<NvmlDeviceGetUtilizationRates>(GetProcAddress(nvml_module, "nvmlDeviceGetUtilizationRates"));
        nvml_get_memory_info = reinterpret_cast<NvmlDeviceGetMemoryInfo>(GetProcAddress(nvml_module, "nvmlDeviceGetMemoryInfo"));
        if(!init || !nvml_shutdown || !nvml_get_count || !nvml_get_device || !nvml_get_temperature || !nvml_get_utilization)
        {
            FreeLibrary(nvml_module);
            nvml_module = nullptr;
            return;
        }
        nvml_initialized = init() == 0;
    }

    void ReadNvidiaMetrics(ThermalrightSystemMetrics& metrics)
    {
        if(!nvml_initialized) return;
        unsigned int device_count = 0;
        if(nvml_get_count(&device_count) != 0) return;

        for(unsigned int index = 0; index < device_count; ++index)
        {
            NvmlDevice device = nullptr;
            if(nvml_get_device(index, &device) != 0 || !device) continue;

            unsigned int temperature = 0;
            if(nvml_get_temperature(device, 0, &temperature) == 0 && temperature <= 150)
            {
                metrics.gpu_temp_c = static_cast<int>(temperature);
                metrics.gpu_temp_valid = true;
            }

            NvmlUtilization utilization{};
            if(nvml_get_utilization(device, &utilization) == 0 && utilization.gpu <= 100)
            {
                metrics.gpu_load_pct = static_cast<int>(utilization.gpu);
                metrics.gpu_load_valid = true;
            }
            NvmlMemoryInfo memory{};
            if(nvml_get_memory_info && nvml_get_memory_info(device, &memory) == 0
                && memory.total > 0 && memory.used <= memory.total)
            {
                metrics.gpu_memory_used_bytes = memory.used;
                metrics.gpu_memory_total_bytes = memory.total;
                metrics.gpu_memory_valid = true;
            }
            if(metrics.gpu_temp_valid && metrics.gpu_load_valid) return;
        }
    }

    void InitializeWindowsGpuCounter()
    {
        if(PdhOpenQueryW(nullptr, 0, &gpu_query) != ERROR_SUCCESS) return;
        if(PdhAddEnglishCounterW(gpu_query, L"\\GPU Engine(*)\\Utilization Percentage", 0,
                                 &gpu_utilization_counter) != ERROR_SUCCESS)
        {
            PdhCloseQuery(gpu_query);
            gpu_query = nullptr;
            gpu_utilization_counter = nullptr;
            return;
        }
        PdhCollectQueryData(gpu_query);
    }

    bool ReadWindowsGpuLoad(int& load_pct)
    {
        if(!gpu_query) InitializeWindowsGpuCounter();
        if(!gpu_query || !gpu_utilization_counter || PdhCollectQueryData(gpu_query) != ERROR_SUCCESS) return false;
        DWORD buffer_size = 0;
        DWORD item_count = 0;
        const PDH_STATUS size_status = PdhGetFormattedCounterArrayW(gpu_utilization_counter, PDH_FMT_DOUBLE,
                                                                     &buffer_size, &item_count, nullptr);
        if(size_status != PDH_MORE_DATA || buffer_size == 0 || item_count == 0) return false;
        std::vector<unsigned char> buffer(buffer_size);
        auto* items = reinterpret_cast<PPDH_FMT_COUNTERVALUE_ITEM_W>(buffer.data());
        const PDH_STATUS read_status = PdhGetFormattedCounterArrayW(gpu_utilization_counter, PDH_FMT_DOUBLE,
                                                                     &buffer_size, &item_count, items);
        if(read_status != ERROR_SUCCESS) return false;
        double combined = 0.0;
        bool found_value = false;
        for(DWORD index = 0; index < item_count; ++index)
        {
            const PDH_FMT_COUNTERVALUE& value = items[index].FmtValue;
            if((value.CStatus == PDH_CSTATUS_VALID_DATA || value.CStatus == PDH_CSTATUS_NEW_DATA)
                && std::isfinite(value.doubleValue) && value.doubleValue >= 0.0)
            {
                combined += value.doubleValue;
                found_value = true;
            }
        }
        if(!found_value) return false;
        load_pct = static_cast<int>(std::min(100.0, combined) + 0.5);
        return true;
    }

    void ReadSystemMemory(ThermalrightSystemMetrics& metrics)
    {
        MEMORYSTATUSEX memory{};
        memory.dwLength = sizeof(memory);
        if(GlobalMemoryStatusEx(&memory) && memory.ullTotalPhys > 0)
        {
            metrics.ram_total_bytes = memory.ullTotalPhys;
            metrics.ram_used_bytes = memory.ullTotalPhys - memory.ullAvailPhys;
            metrics.ram_valid = true;
        }
    }

    void ReadCpuLoad(ThermalrightSystemMetrics& metrics)
    {
        FILETIME idle{};
        FILETIME kernel{};
        FILETIME user{};
        if(!GetSystemTimes(&idle, &kernel, &user))
        {
            has_cpu_sample = false;
            return;
        }

        if(has_cpu_sample)
        {
            const uint64_t idle_delta = FileTimeValue(idle) - FileTimeValue(previous_idle);
            const uint64_t kernel_delta = FileTimeValue(kernel) - FileTimeValue(previous_kernel);
            const uint64_t user_delta = FileTimeValue(user) - FileTimeValue(previous_user);
            const uint64_t total_delta = kernel_delta + user_delta;
            if(total_delta > 0 && idle_delta <= total_delta)
            {
                const double busy = 100.0 * static_cast<double>(total_delta - idle_delta) / static_cast<double>(total_delta);
                metrics.cpu_load_pct = static_cast<int>(busy + 0.5);
                metrics.cpu_load_valid = true;
            }
        }

        previous_idle = idle;
        previous_kernel = kernel;
        previous_user = user;
        has_cpu_sample = true;
    }
};

BuiltInDiagnosticsReader::BuiltInDiagnosticsReader() : impl(new Impl)
{
}

BuiltInDiagnosticsReader::~BuiltInDiagnosticsReader()
{
    delete impl;
}

bool BuiltInDiagnosticsReader::TryRead(ThermalrightSystemMetrics& metrics)
{
    metrics = ThermalrightSystemMetrics{};
    impl->ReadCpuLoad(metrics);
    metrics.cpu_temp_valid = impl->ReadCpuTemperature(metrics.cpu_temp_c);
    impl->ReadNvidiaMetrics(metrics);
    if(!metrics.gpu_load_valid)
    {
        metrics.gpu_load_valid = impl->ReadWindowsGpuLoad(metrics.gpu_load_pct);
    }
    impl->ReadSystemMemory(metrics);
    return metrics.cpu_temp_valid || metrics.cpu_load_valid || metrics.gpu_temp_valid || metrics.gpu_load_valid
        || metrics.ram_valid || metrics.gpu_memory_valid;
}

