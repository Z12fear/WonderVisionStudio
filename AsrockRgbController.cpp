#include "AsrockRgbController.h"
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <QCoreApplication>
#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLibrary>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QUrl>
#include <cstring>

namespace {
    constexpr ULONG64 kAsrockAddress = 0x6A;
    constexpr ULONG64 kSmbusBlockData = 5;
    constexpr ULONG64 kFirmwareRegister = 0x00;
    constexpr ULONG64 kModeRegister = 0x30;
    constexpr ULONG64 kLedSelectRegister = 0x31;
    constexpr ULONG64 kColorRegister = 0x34;
    constexpr ULONG64 kLedConfigRegister = 0x33;
    constexpr ULONG64 kStaticMode = 0x11;
    constexpr ULONG64 kAddressableHeaderSelector = 0x19;
    constexpr char kPawnIoSetupUrl[] = "https://github.com/namazso/PawnIO.Setup/releases/download/2.2.0/PawnIO_setup.exe";
    constexpr char kPawnIoSetupSha256[] = "1f519a22e47187f70a1379a48ca604981c4fc694f4e65b734aaa74a9fba3032";

    using OpenFn = HRESULT (WINAPI*)(HANDLE*);
    using LoadFn = HRESULT (WINAPI*)(HANDLE, const UCHAR*, SIZE_T);
    using ExecuteFn = HRESULT (WINAPI*)(HANDLE, PCSTR, const ULONG64*, SIZE_T, PULONG64, SIZE_T, PSIZE_T);
    using CloseFn = HRESULT (WINAPI*)(HANDLE);

    QString FormatHresult(const QString& operation, HRESULT hr) {
        return QStringLiteral("%1 failed (0x%2).").arg(operation)
            .arg(static_cast<qulonglong>(static_cast<quint32>(hr)), 8, 16, QLatin1Char('0'));
    }

    QString FindPawnIoDirectory() {
        const QStringList keys {
            QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\PawnIO"),
            QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\PawnIO")
        };
        for(const QString& key : keys) {
            QSettings settings(key, QSettings::NativeFormat);
            const QString path = settings.value(QStringLiteral("InstallLocation")).toString();
            if(!path.isEmpty() && QFileInfo::exists(QDir(path).filePath(QStringLiteral("PawnIOLib.dll"))))
                return path;
        }
        QString programFiles = qEnvironmentVariable("ProgramW6432");
        if(programFiles.isEmpty()) programFiles = qEnvironmentVariable("ProgramFiles");
        if(programFiles.isEmpty()) return QString();
        const QString fallback = QDir(programFiles).filePath(QStringLiteral("PawnIO"));
        return QFileInfo::exists(QDir(fallback).filePath(QStringLiteral("PawnIOLib.dll"))) ? fallback : QString();
    }

    class SmbusMutex {
    public:
        explicit SmbusMutex(QString* error) {
            handle = CreateMutexW(nullptr, FALSE, L"Global\\Access_SMBUS.HTP.Method");
            if(!handle) {
                if(error) *error = QStringLiteral("Could not open the shared SMBus lock.");
                return;
            }
            const DWORD result = WaitForSingleObject(handle, 5000);
            if(result == WAIT_OBJECT_0 || result == WAIT_ABANDONED) { locked = true; return; }
            if(error) *error = QStringLiteral("The motherboard SMBus is busy. Try again in a moment.");
        }
        ~SmbusMutex() {
            if(locked) ReleaseMutex(handle);
            if(handle) CloseHandle(handle);
        }
        bool IsAcquired() const { return locked; }
    private:
        HANDLE handle = nullptr;
        bool locked = false;
    };

    bool ExecuteCall(ExecuteFn execute, HANDLE executor, const char* name,
                     const ULONG64* input, SIZE_T inputSize, ULONG64* output,
                     SIZE_T outputSize, QString* error) {
        SIZE_T written = 0;
        const HRESULT hr = execute(executor, name, input, inputSize, output, outputSize, &written);
        if(FAILED(hr)) {
            if(error) *error = FormatHresult(QString::fromLatin1(name), hr);
            return false;
        }
        return true;
    }

    bool ReadBlock(ExecuteFn execute, HANDLE executor, ULONG64 reg, QByteArray* bytes, QString* error) {
        ULONG64 input[4] = { kAsrockAddress, 1, reg, kSmbusBlockData };
        ULONG64 output[5] = {};
        if(!ExecuteCall(execute, executor, "ioctl_smbus_xfer", input, 4, output, 5, error)) return false;
        const int length = static_cast<int>(output[0] & 0xFF);
        if(length > 32) {
            if(error) *error = QStringLiteral("The ASRock lighting controller returned an invalid SMBus response.");
            return false;
        }
        bytes->clear();
        bytes->reserve(length);
        for(int i = 0; i < length; ++i)
            bytes->append(static_cast<char>((output[1 + i / 8] >> ((i % 8) * 8)) & 0xFF));
        return true;
    }

    bool WriteBlock(ExecuteFn execute, HANDLE executor, ULONG64 reg, const QByteArray& bytes, QString* error) {
        if(bytes.isEmpty() || bytes.size() > 32) {
            if(error) *error = QStringLiteral("The requested lighting update has an invalid size.");
            return false;
        }
        ULONG64 input[9] = { kAsrockAddress, 0, reg, kSmbusBlockData };
        for(int offset = 0; offset <= bytes.size(); ++offset) {
            const ULONG64 value = offset == 0 ? static_cast<ULONG64>(bytes.size())
                : static_cast<ULONG64>(static_cast<unsigned char>(bytes.at(offset - 1)));
            input[4 + offset / 8] |= value << ((offset % 8) * 8);
        }
        return ExecuteCall(execute, executor, "ioctl_smbus_xfer", input, 9, nullptr, 0, error);
    }

    template<typename Operation>
    bool WithI801(Operation operation, QString* error) {
        const QString directory = FindPawnIoDirectory();
        if(directory.isEmpty()) {
            if(error) *error = QStringLiteral("PawnIO is not installed. Use Install driver to add the signed hardware-access driver.");
            return false;
        }
        QLibrary library(QDir(directory).filePath(QStringLiteral("PawnIOLib.dll")));
        if(!library.load()) {
            if(error) *error = QStringLiteral("PawnIOLib.dll could not be loaded from the PawnIO install folder.");
            return false;
        }
        const OpenFn open = reinterpret_cast<OpenFn>(library.resolve("pawnio_open"));
        const LoadFn load = reinterpret_cast<LoadFn>(library.resolve("pawnio_load"));
        const ExecuteFn execute = reinterpret_cast<ExecuteFn>(library.resolve("pawnio_execute"));
        const CloseFn close = reinterpret_cast<CloseFn>(library.resolve("pawnio_close"));
        if(!open || !load || !execute || !close) {
            if(error) *error = QStringLiteral("The installed PawnIO library is missing a required function.");
            return false;
        }
        QFile module(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("modules/SmbusI801.bin")));
        if(!module.open(QIODevice::ReadOnly)) {
            if(error) *error = QStringLiteral("The signed Intel SMBus module is missing from the app package.");
            return false;
        }
        const QByteArray moduleBytes = module.readAll();
        if(moduleBytes.isEmpty()) {
            if(error) *error = QStringLiteral("The Intel SMBus module file is empty.");
            return false;
        }
        HANDLE executor = nullptr;
        HRESULT hr = open(&executor);
        if(FAILED(hr) || !executor) {
            if(error) *error = QStringLiteral("PawnIO could not open the hardware device. Windows may require this app to run as administrator.");
            return false;
        }
        hr = load(executor, reinterpret_cast<const UCHAR*>(moduleBytes.constData()), static_cast<SIZE_T>(moduleBytes.size()));
        if(FAILED(hr)) {
            if(error) *error = FormatHresult(QStringLiteral("Loading the signed Intel SMBus module"), hr);
            close(executor);
            return false;
        }
        bool success = false;
        {
            SmbusMutex mutex(error);
            if(mutex.IsAcquired()) {
                ULONG64 identity[3] = {};
                if(ExecuteCall(execute, executor, "ioctl_identity", nullptr, 0, identity, 3, error)) {
                    char identityText[4] = {};
                    std::memcpy(identityText, &identity[0], sizeof(identityText));
                    if(QByteArray(identityText, 4) != QByteArrayLiteral("i801")) {
                        if(error) *error = QStringLiteral("PawnIO loaded, but the available controller is not the supported Intel i801 SMBus.");
                    } else success = operation(execute, executor, error);
                }
            }
        }
        close(executor);
        return success;
    }
}

AsrockRgbController::AsrockRgbController(QObject* parent)
    : QObject(parent), network(new QNetworkAccessManager(this)), download_reply(nullptr) {}

QString AsrockRgbController::PawnIoLibraryPath() const {
    const QString directory = FindPawnIoDirectory();
    return directory.isEmpty() ? QString() : QDir(directory).filePath(QStringLiteral("PawnIOLib.dll"));
}

QString AsrockRgbController::ModulePath() const {
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("modules/SmbusI801.bin"));
}

QString AsrockRgbController::DriverStatus() const {
    if(PawnIoLibraryPath().isEmpty())
        return QStringLiteral("Lighting driver not installed. Install PawnIO once to enable motherboard RGB control.");
    if(!QFileInfo::exists(ModulePath()))
        return QStringLiteral("The app package is missing its signed Intel SMBus module.");
    return QStringLiteral("PawnIO library found. Check controller to confirm hardware access and ASRock lighting support.");
}

QString AsrockRgbController::CheckController() {
    QString status;
    QByteArray firmware;
    const bool detected = WithI801([&](ExecuteFn execute, HANDLE executor, QString* error) {
        if(!ReadBlock(execute, executor, kFirmwareRegister, &firmware, error)) return false;
        if(firmware.size() != 2) {
            if(error) *error = QStringLiteral("No compatible ASRock Polychrome controller replied at SMBus address 0x6A.");
            return false;
        }
        const int major = static_cast<unsigned char>(firmware.at(0));
        const int minor = static_cast<unsigned char>(firmware.at(1));
        if(major != 3) {
            if(error) *error = QStringLiteral("ASRock lighting firmware %1.%2 was found, but this build only writes to Polychrome v3.").arg(major).arg(minor);
            return false;
        }
        QByteArray ledConfig;
        if(!ReadBlock(execute, executor, kLedConfigRegister, &ledConfig, error)) return false;
        if(ledConfig.size() != 6) {
            if(error) *error = QStringLiteral("The controller version matched, but its lighting-zone data did not. No lighting changes were sent.");
            return false;
        }
        if(error) *error = QStringLiteral("Supported ASRock Polychrome v3 controller detected (firmware %1.%2).").arg(major).arg(minor);
        return true;
    }, &status);
    if(!detected && status.isEmpty()) status = QStringLiteral("No compatible lighting controller was detected.");
    emit statusChanged(status);
    return status;
}

bool AsrockRgbController::ApplyStaticColor(const QColor& color, QString* resultStatus) {
    QString status;
    if(!color.isValid()) {
        status = QStringLiteral("Choose a valid color first.");
        if(resultStatus) *resultStatus = status;
        emit statusChanged(status);
        return false;
    }
    const bool applied = WithI801([&](ExecuteFn execute, HANDLE executor, QString* error) {
        QByteArray firmware;
        if(!ReadBlock(execute, executor, kFirmwareRegister, &firmware, error)) return false;
        if(firmware.size() != 2 || static_cast<unsigned char>(firmware.at(0)) != 3) {
            if(error) *error = QStringLiteral("No supported ASRock Polychrome v3 controller was confirmed. No lighting changes were sent.");
            return false;
        }
        QByteArray ledConfig;
        if(!ReadBlock(execute, executor, kLedConfigRegister, &ledConfig, error)) return false;
        if(ledConfig.size() != 6) {
            if(error) *error = QStringLiteral("The lighting-zone data did not match the supported controller. No lighting changes were sent.");
            return false;
        }
        if(!WriteBlock(execute, executor, kModeRegister, QByteArray(1, static_cast<char>(kStaticMode)), error)) return false;
        Sleep(2);
        if(!WriteBlock(execute, executor, kLedSelectRegister, QByteArray(1, static_cast<char>(kAddressableHeaderSelector)), error)) return false;
        Sleep(2);
        QByteArray rgb;
        rgb.append(static_cast<char>(color.red()));
        rgb.append(static_cast<char>(color.green()));
        rgb.append(static_cast<char>(color.blue()));
        if(!WriteBlock(execute, executor, kColorRegister, rgb, error)) return false;
        if(error) *error = QStringLiteral("Static color applied to the ASRock addressable-lighting group.");
        return true;
    }, &status);
    if(!applied && status.isEmpty()) status = QStringLiteral("The lighting update failed.");
    if(resultStatus) *resultStatus = status;
    emit statusChanged(status);
    return applied;
}

void AsrockRgbController::InstallDriver() {
    if(download_reply) {
        emit statusChanged(QStringLiteral("PawnIO driver download is already running."));
        return;
    }
    QNetworkRequest request(QUrl(QString::fromLatin1(kPawnIoSetupUrl)));
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    download_reply = network->get(request);
    QNetworkReply* reply = download_reply;
    emit statusChanged(QStringLiteral("Downloading the official PawnIO installer and checking SHA-256..."));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray bytes = reply->readAll();
        const auto networkError = reply->error();
        const QString networkErrorText = reply->errorString();
        reply->deleteLater();
        download_reply = nullptr;
        if(networkError != QNetworkReply::NoError) {
            emit statusChanged(QStringLiteral("PawnIO download failed: %1").arg(networkErrorText));
            return;
        }
        if(bytes.isEmpty() || bytes.size() > 8 * 1024 * 1024) {
            emit statusChanged(QStringLiteral("The PawnIO installer download had an unexpected size."));
            return;
        }
        const QString actualHash = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
        if(actualHash != QString::fromLatin1(kPawnIoSetupSha256)) {
            emit statusChanged(QStringLiteral("The installer hash did not match the pinned official release; it was not started."));
            return;
        }
        const QString tempPath = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
            .filePath(QStringLiteral("PawnIO_setup_2.2.0.exe"));
        QSaveFile file(tempPath);
        if(!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            emit statusChanged(QStringLiteral("The verified installer could not be saved to the temporary folder."));
            return;
        }
        const QString absolutePath = QFileInfo(tempPath).absoluteFilePath();
        SHELLEXECUTEINFOW info = {};
        info.cbSize = sizeof(info);
        info.fMask = SEE_MASK_NOCLOSEPROCESS;
        info.lpVerb = L"runas";
        info.lpFile = reinterpret_cast<LPCWSTR>(absolutePath.utf16());
        info.nShow = SW_SHOWNORMAL;
        if(!ShellExecuteExW(&info)) {
            const DWORD code = GetLastError();
            emit statusChanged(code == ERROR_CANCELLED
                ? QStringLiteral("Driver setup was cancelled. No driver was installed.")
                : QStringLiteral("Windows could not start PawnIO setup (error %1).").arg(code));
            return;
        }
        if(info.hProcess) CloseHandle(info.hProcess);
        emit statusChanged(QStringLiteral("Finish the official setup, then click Check controller. Hardware access may require running this app as administrator."));
    });
}
