#pragma once

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

#include <QMainWindow>
#include <QColor>
#include <QImage>
#include <QImageReader>

#include "BuiltInDiagnosticsReader.h"
#include "ThermalrightSystemMetrics.h"
#include "WonderVisionDevice.h"
#include "AsrockRgbController.h"

class QCheckBox;
class QCloseEvent;
class QComboBox;
class QFontComboBox;
class QLabel;
class QMovie;
class QPlainTextEdit;
class QPushButton;
class QSystemTrayIcon;
class QSlider;
class QTabWidget;
class QTimer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(bool start_screen_on_launch = false, bool start_minimized_to_tray = false, QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void OpenMedia();
    void StartScreen();
    void StopScreen();
    void RefreshDiagnostics();
    void Tick();
    void SaveConfiguration();
    void LoadConfiguration();
    void OnStartWithWindowsChanged(bool enabled);
    void RetryStartupScreen();

private:
    void BuildUi();
    void SensorLoop();
    void ApplyDiagnostics();
    bool LoadMedia(const QString& path);
    bool SaveConfigurationToPath(const QString& path, bool remember_path);
    bool LoadConfigurationFromPath(const QString& path);
    void LoadLastConfiguration();
    void UpdateColorButton(QPushButton* button, const QColor& color);
    void RefreshStartupRegistration();
    QImage ComposeFrame();
    QString OverlayText() const;
    void SetUiStatus(const QString& text);

    QWidget* preview;
    QLabel* preview_image;
    QLabel* media_name;
    QLabel* sensor_status;
    QLabel* cpu_temp_value;
    QLabel* cpu_load_value;
    QLabel* gpu_temp_value;
    QLabel* gpu_load_value;
    QLabel* ram_usage_value;
    QLabel* gpu_memory_value;
    QLabel* device_status;
    QPushButton* start_button;
    QPushButton* stop_button;
    QPushButton* save_config_button;
    QPushButton* load_config_button;
    QCheckBox* start_with_windows_checkbox;
    QComboBox* fit_combo;
    QSlider* frame_rate_slider;
    QLabel* frame_rate_value_label;
    QCheckBox* show_cpu_temp;
    QCheckBox* show_cpu_load;
    QCheckBox* show_gpu_temp;
    QCheckBox* show_gpu_load;
    QCheckBox* show_ram;
    QCheckBox* show_gpu_memory;
    QCheckBox* show_clock;
    QCheckBox* rotate_180_checkbox;
    QCheckBox* bold_text;
    QCheckBox* italic_text;
    QCheckBox* outline_text;
    QSlider* font_size_slider;
    QSlider* text_x_slider;
    QSlider* text_y_slider;
    QSlider* background_opacity_slider;
    QSlider* outline_width_slider;
    QSlider* corner_radius_slider;
    QSlider* text_padding_slider;
    QFontComboBox* font_family_combo;
    QPushButton* text_color_button;
    QPushButton* background_color_button;
    QPushButton* outline_color_button;
    QPlainTextEdit* custom_text_edit;
    QComboBox* text_alignment_combo;
    QColor overlay_text_color;
    QColor overlay_background_color;
    QColor overlay_outline_color;
    QLabel* rgb_status_label = nullptr;
    QPushButton* rgb_color_button = nullptr;
    QLabel* rgb_color_hex_label = nullptr;
    QColor rgb_selected_color = QColor(35, 150, 255);
    AsrockRgbController rgb_controller;
    QTimer* ui_timer;

    std::unique_ptr<QImageReader> reader;
    QMovie* movie;
    QString media_path;
    QString last_config_path;
    QImage media_frame;
    QImage scaled_media_frame;
    QSize scaled_media_size;
    bool media_scale_dirty;
    bool output_dirty;
    bool animated;
    QString last_overlay_text;
    QSize last_preview_size;
    QString last_device_status;
    QImage composed_frame;
    WonderVisionDevice device;
    std::atomic<bool> sensor_stop;
    std::atomic<bool> refresh_diagnostics_requested;
    std::atomic<bool> diagnostics_updated;
    std::thread sensor_thread;
    std::condition_variable sensor_condition;
    std::mutex sensor_wait_mutex;
    mutable std::mutex sensor_mutex;
    ThermalrightSystemMetrics metrics;
    QSystemTrayIcon* tray_icon;
    QTimer* startup_retry_timer;
    int startup_retry_count;
    bool startup_screen_pending;
    bool quit_requested;

protected:
    void closeEvent(QCloseEvent* event) override;
};
