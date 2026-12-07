#include "MainWindow.h"
#include "AsrockRgbController.h"

#include <chrono>

#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMovie>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPlainTextEdit>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSizePolicy>
#include <QSplitter>
#include <QStringList>
#include <QStatusBar>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QSettings>
#include <QStandardPaths>
#include <QTransform>
#include <QTimer>
#include <QTabWidget>
#include <QVBoxLayout>

namespace
{
    QString Metric(int value, bool valid, const QString& suffix)
    {
        return valid ? QString::number(value) + suffix : QStringLiteral("--") + suffix;
    }

    QString MemoryMetric(unsigned long long used_bytes, unsigned long long total_bytes, bool valid)
    {
        if(!valid || total_bytes == 0) return QStringLiteral("--");
        constexpr double bytes_per_gb = 1024.0 * 1024.0 * 1024.0;
        return QStringLiteral("%1 / %2 GB")
            .arg(static_cast<double>(used_bytes) / bytes_per_gb, 0, 'f', 1)
            .arg(static_cast<double>(total_bytes) / bytes_per_gb, 0, 'f', 1);
    }
}
MainWindow::MainWindow(bool start_screen_on_launch, bool start_minimized_to_tray, QWidget* parent)
    : QMainWindow(parent), preview(nullptr), preview_image(nullptr), media_name(nullptr),
      sensor_status(nullptr), cpu_temp_value(nullptr), cpu_load_value(nullptr), gpu_temp_value(nullptr), gpu_load_value(nullptr),
      ram_usage_value(nullptr), gpu_memory_value(nullptr),
      device_status(nullptr), start_button(nullptr), stop_button(nullptr),
      save_config_button(nullptr), load_config_button(nullptr), start_with_windows_checkbox(nullptr),
      fit_combo(nullptr), frame_rate_slider(nullptr), frame_rate_value_label(nullptr), show_cpu_temp(nullptr), show_cpu_load(nullptr),
      show_gpu_temp(nullptr), show_gpu_load(nullptr), show_ram(nullptr), show_gpu_memory(nullptr), show_clock(nullptr), rotate_180_checkbox(nullptr), bold_text(nullptr), italic_text(nullptr),
      outline_text(nullptr),
      font_size_slider(nullptr), text_x_slider(nullptr), text_y_slider(nullptr), background_opacity_slider(nullptr),
      outline_width_slider(nullptr), corner_radius_slider(nullptr), text_padding_slider(nullptr),
      font_family_combo(nullptr), text_color_button(nullptr), background_color_button(nullptr), outline_color_button(nullptr),
      custom_text_edit(nullptr),
      text_alignment_combo(nullptr), overlay_text_color(Qt::white), overlay_background_color(0, 0, 0),
      overlay_outline_color(Qt::black),
      ui_timer(nullptr), movie(nullptr), media_scale_dirty(true), output_dirty(true), animated(false), sensor_stop(false),
      refresh_diagnostics_requested(true), diagnostics_updated(false),
      tray_icon(nullptr),
      startup_retry_timer(nullptr), startup_retry_count(0), startup_screen_pending(false), quit_requested(false)
{
    setWindowTitle(QStringLiteral("Mjolnir Vision Studio"));
    resize(1180, 800);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #0b1220; color: #e7edf6; font-family: 'Segoe UI'; font-size: 9pt; }"
        "QGroupBox { background: #111b2b; border: 1px solid #263750; border-radius: 9px; margin-top: 14px; padding: 12px 10px 10px 10px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; color: #c8d6e9; }"
        "QPushButton { background: #2169d5; color: #ffffff; border: 1px solid #347be4; border-radius: 6px; padding: 8px 12px; font-weight: 600; }"
        "QPushButton:hover { background: #2b78eb; } QPushButton:pressed { background: #174da5; } QPushButton:disabled { background: #202d40; color: #77869b; border-color: #2a394d; }"
        "QPushButton#secondaryButton { background: #1a273a; border-color: #334760; color: #d5e1f0; } QPushButton#secondaryButton:hover { background: #24364e; }"
        "QPushButton#stopButton { background: #752f3a; border-color: #a24753; } QPushButton#stopButton:hover { background: #8f3948; }"
        "QTabWidget::pane { background: #0e1726; border: 1px solid #263750; border-radius: 7px; top: -1px; }"
        "QTabBar::tab { background: #111b2b; color: #aabbd0; padding: 9px 14px; margin-right: 3px; border: 1px solid #24344b; border-bottom: 0; border-top-left-radius: 6px; border-top-right-radius: 6px; }"
        "QTabBar::tab:selected { background: #1c2b40; color: #ffffff; } QTabBar::tab:hover { color: #ffffff; }"
        "QComboBox, QFontComboBox, QPlainTextEdit { background: #0b1422; border: 1px solid #30435c; border-radius: 5px; padding: 6px; selection-background-color: #2169d5; }"
        "QComboBox QAbstractItemView { background: #111b2b; border: 1px solid #30435c; selection-background-color: #2169d5; }"
        "QCheckBox { spacing: 9px; padding: 3px 1px; } QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #52657e; border-radius: 4px; background: #0b1422; }"
        "QCheckBox::indicator:checked { background: #2169d5; border-color: #4e91f5; } QCheckBox::indicator:hover { border-color: #70a7fa; }"
        "QSlider::groove:horizontal { height: 4px; background: #263750; border-radius: 2px; } QSlider::sub-page:horizontal { background: #347be4; border-radius: 2px; } QSlider::handle:horizontal { background: #e7edf6; border: 2px solid #347be4; width: 13px; margin: -6px 0; border-radius: 7px; }"
        "QScrollArea { border: none; background: transparent; } QScrollBar:vertical { background: #0b1220; width: 10px; margin: 2px; } QScrollBar::handle:vertical { background: #354963; min-height: 24px; border-radius: 4px; } QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QStatusBar { background: #0a101c; color: #9fb0c5; border-top: 1px solid #1f2e43; }"
        "QLabel#mutedLabel { color: #9aabc1; font-weight: 400; } QFrame#metricCard { background: #0d1726; border: 1px solid #263750; border-radius: 8px; }"
        "QLabel#metricValue { color: #f0f5fb; font-size: 17pt; font-weight: 700; }"
        "QSplitter::handle { background: #18263a; width: 5px; }"));
    BuildUi();

    ui_timer = new QTimer(this);
    ui_timer->setInterval(qMax(50, 1000 / frame_rate_slider->value()));
    device.SetFrameRate(frame_rate_slider->value());
    connect(ui_timer, &QTimer::timeout, this, &MainWindow::Tick);
    ui_timer->start();

    startup_retry_timer = new QTimer(this);
    startup_retry_timer->setInterval(5000);
    connect(startup_retry_timer, &QTimer::timeout, this, &MainWindow::RetryStartupScreen);

    LoadLastConfiguration();
    RefreshStartupRegistration();
    sensor_thread = std::thread(&MainWindow::SensorLoop, this);
    statusBar()->showMessage(QStringLiteral("Open an image or GIF to begin."));
    if(start_screen_on_launch)
    {
        QTimer::singleShot(1800, this, [this]()
        {
            if(!media_frame.isNull())
            {
                startup_screen_pending = true;
                startup_retry_count = 0;
                StartScreen();
                startup_retry_timer->start();
            }
            else SetUiStatus(QStringLiteral("Save a config with an image before enabling screen startup."));
        });
    }
    if(start_minimized_to_tray && !QSystemTrayIcon::isSystemTrayAvailable())
    {
        SetUiStatus(QStringLiteral("Waiting for the Windows system tray icon to become available."));
    }
}

MainWindow::~MainWindow()
{
    device.Stop();
    sensor_stop = true;
    sensor_condition.notify_all();
    if(sensor_thread.joinable())
    {
        sensor_thread.join();
    }
}

void MainWindow::BuildUi()
{
    QWidget* central = new QWidget(this);
    QHBoxLayout* root = new QHBoxLayout(central);
    root->setContentsMargins(14, 14, 14, 10);
    root->setSpacing(14);
    QSplitter* splitter = new QSplitter(Qt::Horizontal, central);

    preview = new QWidget(splitter);
    QVBoxLayout* preview_layout = new QVBoxLayout(preview);
    preview_layout->setContentsMargins(0, 0, 0, 0);
    preview_layout->setSpacing(10);
    QHBoxLayout* file_row = new QHBoxLayout();
    file_row->setSpacing(10);
    QPushButton* open_button = new QPushButton(QStringLiteral("Open Image / GIF..."), preview);
    open_button->setObjectName(QStringLiteral("secondaryButton"));
    media_name = new QLabel(QStringLiteral("No file selected"), preview);
    media_name->setWordWrap(true);
    file_row->addWidget(open_button);
    file_row->addWidget(media_name, 1);
    preview_layout->addLayout(file_row);

    preview_image = new QLabel(preview);
    preview_image->setMinimumSize(540, 300);
    preview_image->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    preview_image->setAlignment(Qt::AlignCenter);
    preview_image->setStyleSheet(QStringLiteral("QLabel { background: #070d17; border: 1px solid #2c3e56; border-radius: 8px; color: #9aabc1; }"));
    preview_image->setText(QStringLiteral("Your screen preview will appear here"));
    preview_layout->addWidget(preview_image, 1);

    QScrollArea* controls_scroll = new QScrollArea(splitter);
    controls_scroll->setWidgetResizable(true);
    QWidget* controls = new QWidget(controls_scroll);
    controls->setMinimumWidth(350);
    QVBoxLayout* controls_layout = new QVBoxLayout(controls);
    controls_layout->setContentsMargins(2, 2, 4, 2);
    controls_layout->setSpacing(10);

    QGroupBox* device_group = new QGroupBox(QStringLiteral("Mjolnir Vision"), controls);
    QVBoxLayout* device_layout = new QVBoxLayout(device_group);
    device_status = new QLabel(device.Status(), device_group);
    device_status->setWordWrap(true);
    device_layout->addWidget(device_status);
    QHBoxLayout* device_buttons = new QHBoxLayout();
    start_button = new QPushButton(QStringLiteral("Start Screen"), device_group);
    stop_button = new QPushButton(QStringLiteral("Stop"), device_group);
    stop_button->setObjectName(QStringLiteral("stopButton"));
    stop_button->setEnabled(false);
    device_buttons->addWidget(start_button);
    device_buttons->addWidget(stop_button);
    device_layout->addLayout(device_buttons);
    QHBoxLayout* config_buttons = new QHBoxLayout();
    save_config_button = new QPushButton(QStringLiteral("Save Config..."), device_group);
    load_config_button = new QPushButton(QStringLiteral("Load Config..."), device_group);
    save_config_button->setObjectName(QStringLiteral("secondaryButton"));
    load_config_button->setObjectName(QStringLiteral("secondaryButton"));
    config_buttons->addWidget(save_config_button);
    config_buttons->addWidget(load_config_button);
    device_layout->addLayout(config_buttons);
    controls_layout->addWidget(device_group);

    QTabWidget* tabs = new QTabWidget(controls);

    QWidget* display_page = new QWidget(tabs);
    QVBoxLayout* display_layout = new QVBoxLayout(display_page);
    QGroupBox* items_group = new QGroupBox(QStringLiteral("On-screen diagnostics"), display_page);
    QVBoxLayout* items_layout = new QVBoxLayout(items_group);
    show_cpu_temp = new QCheckBox(QStringLiteral("Show CPU temperature"), items_group);
    show_cpu_load = new QCheckBox(QStringLiteral("Show CPU usage"), items_group);
    show_gpu_temp = new QCheckBox(QStringLiteral("Show GPU temperature"), items_group);
    show_gpu_load = new QCheckBox(QStringLiteral("Show GPU load"), items_group);
    show_ram = new QCheckBox(QStringLiteral("Show RAM usage"), items_group);
    show_gpu_memory = new QCheckBox(QStringLiteral("Show GPU memory"), items_group);
    show_clock = new QCheckBox(QStringLiteral("Show clock"), items_group);
    rotate_180_checkbox = new QCheckBox(QStringLiteral("Rotate 180 degrees (image + stats)"), items_group);

    show_cpu_temp->setChecked(true);
    show_cpu_load->setChecked(true);
    show_gpu_temp->setChecked(true);
    show_gpu_load->setChecked(true);
    show_ram->setChecked(false);
    show_gpu_memory->setChecked(false);
    show_clock->setChecked(true);
    rotate_180_checkbox->setChecked(false);
    show_cpu_temp->setToolTip(QStringLiteral("Toggle this diagnostic on or off independently."));
    show_cpu_load->setToolTip(QStringLiteral("Toggle CPU usage on or off independently."));
    show_gpu_temp->setToolTip(QStringLiteral("Toggle this diagnostic on or off independently."));
    show_gpu_load->setToolTip(QStringLiteral("Toggle this diagnostic on or off independently."));
    show_ram->setToolTip(QStringLiteral("Optionally include used and total system memory in the display overlay."));
    show_gpu_memory->setToolTip(QStringLiteral("Optionally include used and total graphics memory in the display overlay."));
    items_layout->addWidget(show_cpu_temp);
    items_layout->addWidget(show_cpu_load);
    items_layout->addWidget(show_gpu_temp);
    items_layout->addWidget(show_gpu_load);
    items_layout->addWidget(show_ram);
    items_layout->addWidget(show_gpu_memory);
    items_layout->addWidget(show_clock);
    items_layout->addWidget(rotate_180_checkbox);
    display_layout->addWidget(items_group);
    QGroupBox* image_group = new QGroupBox(QStringLiteral("Image"), display_page);
    QFormLayout* image_form = new QFormLayout(image_group);
    fit_combo = new QComboBox(image_group);
    fit_combo->addItems({QStringLiteral("Fit image"), QStringLiteral("Fill screen")});
    fit_combo->setCurrentIndex(1);
    image_form->addRow(QStringLiteral("Scale"), fit_combo);
    frame_rate_slider = new QSlider(Qt::Horizontal, image_group);
    frame_rate_slider->setRange(1, 20);
    frame_rate_slider->setValue(5);
    frame_rate_slider->setTickPosition(QSlider::TicksBelow);
    frame_rate_slider->setTickInterval(1);
    frame_rate_slider->setToolTip(QStringLiteral("Lower frame rates reduce USB traffic, image encoding, and display work."));
    frame_rate_value_label = new QLabel(QStringLiteral("5 FPS"), image_group);
    frame_rate_value_label->setMinimumWidth(52);
    frame_rate_value_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QWidget* frame_rate_control = new QWidget(image_group);
    QHBoxLayout* frame_rate_layout = new QHBoxLayout(frame_rate_control);
    frame_rate_layout->setContentsMargins(0, 0, 0, 0);
    frame_rate_layout->addWidget(frame_rate_slider, 1);
    frame_rate_layout->addWidget(frame_rate_value_label);
    image_form->addRow(QStringLiteral("Target FPS"), frame_rate_control);
    display_layout->addWidget(image_group);
    QGroupBox* startup_group = new QGroupBox(QStringLiteral("Startup"), display_page);
    QVBoxLayout* startup_layout = new QVBoxLayout(startup_group);
    start_with_windows_checkbox = new QCheckBox(QStringLiteral("Start screen when I sign in"), startup_group);
    startup_layout->addWidget(start_with_windows_checkbox);
    display_layout->addWidget(startup_group);
    display_layout->addStretch();
    tabs->addTab(display_page, QStringLiteral("Display"));

    QWidget* overlay_page = new QWidget(tabs);
    QVBoxLayout* overlay_page_layout = new QVBoxLayout(overlay_page);
    QGroupBox* overlay_group = new QGroupBox(QStringLiteral("Position and text"), overlay_page);
    QFormLayout* overlay_form = new QFormLayout(overlay_group);
    font_size_slider = new QSlider(Qt::Horizontal, overlay_group);
    font_size_slider->setRange(18, 64);
    font_size_slider->setValue(34);
    text_x_slider = new QSlider(Qt::Horizontal, overlay_group);
    text_x_slider->setRange(0, 100);
    text_x_slider->setValue(4);
    text_y_slider = new QSlider(Qt::Horizontal, overlay_group);
    text_y_slider->setRange(0, 100);
    text_y_slider->setValue(4);
    background_opacity_slider = new QSlider(Qt::Horizontal, overlay_group);
    background_opacity_slider->setRange(0, 255);
    background_opacity_slider->setValue(170);
    font_family_combo = new QFontComboBox(overlay_group);
    font_family_combo->setCurrentFont(QFont(QStringLiteral("Segoe UI")));
    text_color_button = new QPushButton(QStringLiteral("Choose text color..."), overlay_group);
    text_color_button->setStyleSheet(QStringLiteral("background-color: white; color: black;"));
    background_color_button = new QPushButton(QStringLiteral("Choose background..."), overlay_group);
    background_color_button->setStyleSheet(QStringLiteral("background-color: black; color: white;"));
    outline_color_button = new QPushButton(QStringLiteral("Choose outline..."), overlay_group);
    outline_color_button->setStyleSheet(QStringLiteral("background-color: black; color: white;"));
    bold_text = new QCheckBox(QStringLiteral("Bold"), overlay_group);
    bold_text->setChecked(true);
    italic_text = new QCheckBox(QStringLiteral("Italic"), overlay_group);
    outline_text = new QCheckBox(QStringLiteral("Add text outline"), overlay_group);
    outline_width_slider = new QSlider(Qt::Horizontal, overlay_group);
    outline_width_slider->setRange(1, 8);
    outline_width_slider->setValue(2);
    corner_radius_slider = new QSlider(Qt::Horizontal, overlay_group);
    corner_radius_slider->setRange(0, 48);
    corner_radius_slider->setValue(12);
    text_padding_slider = new QSlider(Qt::Horizontal, overlay_group);
    text_padding_slider->setRange(0, 80);
    text_padding_slider->setValue(17);
    text_alignment_combo = new QComboBox(overlay_group);
    text_alignment_combo->addItems({QStringLiteral("Left"), QStringLiteral("Center"), QStringLiteral("Right")});
    QHBoxLayout* style_row = new QHBoxLayout();
    style_row->addWidget(bold_text);
    style_row->addWidget(italic_text);
    overlay_form->addRow(QStringLiteral("Text X"), text_x_slider);
    overlay_form->addRow(QStringLiteral("Text Y"), text_y_slider);
    overlay_form->addRow(QStringLiteral("Text size"), font_size_slider);
    overlay_form->addRow(QStringLiteral("Font"), font_family_combo);
    overlay_form->addRow(QStringLiteral("Style"), style_row);
    overlay_form->addRow(QStringLiteral("Text color"), text_color_button);
    overlay_form->addRow(QStringLiteral("Text alignment"), text_alignment_combo);
    overlay_form->addRow(QStringLiteral("Outline"), outline_text);
    overlay_form->addRow(QStringLiteral("Outline color"), outline_color_button);
    overlay_form->addRow(QStringLiteral("Outline width"), outline_width_slider);
    overlay_form->addRow(QStringLiteral("Background"), background_color_button);
    overlay_form->addRow(QStringLiteral("Background opacity"), background_opacity_slider);
    overlay_form->addRow(QStringLiteral("Corner radius"), corner_radius_slider);
    overlay_form->addRow(QStringLiteral("Text padding"), text_padding_slider);
    overlay_page_layout->addWidget(overlay_group);
    QGroupBox* custom_text_group = new QGroupBox(QStringLiteral("Rewrite the overlay text"), overlay_page);
    QVBoxLayout* custom_text_layout = new QVBoxLayout(custom_text_group);
    custom_text_edit = new QPlainTextEdit(custom_text_group);
    custom_text_edit->setPlaceholderText(QStringLiteral("Example:\nCPU temp {cpu_temp} C\nCPU usage {cpu_load}%\nGPU temp {gpu_temp} C  load {gpu_load}%\nRAM {ram_usage}"));
    custom_text_edit->setMaximumBlockCount(12);
    custom_text_edit->setMaximumHeight(110);
    custom_text_layout->addWidget(custom_text_edit);
    QLabel* custom_text_help = new QLabel(QStringLiteral("Your text replaces the automatic diagnostic lines. Leave it blank to use those lines. Tokens: {cpu_temp}, {cpu_load}, {gpu_temp}, {gpu_load}, {ram_usage}, {gpu_memory}, {clock}."), custom_text_group);
    custom_text_help->setWordWrap(true);
    custom_text_layout->addWidget(custom_text_help);
    overlay_page_layout->addWidget(custom_text_group);
    overlay_page_layout->addStretch();
    tabs->addTab(overlay_page, QStringLiteral("Overlay"));

    QWidget* sensors_page = new QWidget(tabs);
    QVBoxLayout* sensors_page_layout = new QVBoxLayout(sensors_page);
    QGroupBox* sensors_group = new QGroupBox(QStringLiteral("Built-in hardware readings"), sensors_page);
    QVBoxLayout* sensors_layout = new QVBoxLayout(sensors_group);
    sensor_status = new QLabel(QStringLiteral("Starting Windows and graphics-driver diagnostics..."), sensors_group);
    sensor_status->setObjectName(QStringLiteral("mutedLabel"));
    sensor_status->setWordWrap(true);
    sensors_layout->addWidget(sensor_status);
    QGridLayout* metrics_grid = new QGridLayout();
    metrics_grid->setSpacing(9);
    auto add_metric_card = [sensors_group, metrics_grid](int row, int column, const QString& title, QLabel*& value)
    {
        QFrame* card = new QFrame(sensors_group);
        card->setObjectName(QStringLiteral("metricCard"));
        QVBoxLayout* card_layout = new QVBoxLayout(card);
        card_layout->setContentsMargins(11, 9, 11, 9);
        card_layout->setSpacing(5);
        QLabel* name = new QLabel(title, card);
        name->setObjectName(QStringLiteral("mutedLabel"));
        value = new QLabel(QStringLiteral("--"), card);
        value->setObjectName(QStringLiteral("metricValue"));
        card_layout->addWidget(name);
        card_layout->addWidget(value);
        metrics_grid->addWidget(card, row, column);
    };
    add_metric_card(0, 0, QStringLiteral("CPU temperature"), cpu_temp_value);
    add_metric_card(0, 1, QStringLiteral("CPU usage"), cpu_load_value);
    add_metric_card(1, 0, QStringLiteral("GPU temperature"), gpu_temp_value);
    add_metric_card(1, 1, QStringLiteral("GPU load"), gpu_load_value);
    add_metric_card(2, 0, QStringLiteral("System memory"), ram_usage_value);
    add_metric_card(2, 1, QStringLiteral("GPU memory"), gpu_memory_value);
    sensors_layout->addLayout(metrics_grid);
    QLabel* diagnostics_help = new QLabel(QStringLiteral("CPU usage and RAM are read from Windows. GPU load uses the graphics driver or Windows GPU counters; NVIDIA driver telemetry adds temperature and graphics memory. CPU temperature appears only when the PC firmware exposes it to Windows."), sensors_group);
    diagnostics_help->setObjectName(QStringLiteral("mutedLabel"));
    diagnostics_help->setWordWrap(true);
    sensors_layout->addWidget(diagnostics_help);
    QPushButton* refresh_button = new QPushButton(QStringLiteral("Refresh diagnostics"), sensors_group);
    refresh_button->setObjectName(QStringLiteral("secondaryButton"));
    sensors_layout->addWidget(refresh_button);
    sensors_page_layout->addWidget(sensors_group);
    sensors_page_layout->addStretch();
    tabs->addTab(sensors_page, QStringLiteral("Diagnostics"));

    QSettings lighting_settings;
    rgb_selected_color = QColor(lighting_settings.value(QStringLiteral("Lighting/ARGBColor"), QStringLiteral("#2396FF")).toString());
    if(!rgb_selected_color.isValid()) rgb_selected_color = QColor(35, 150, 255);
    QWidget* lighting_page = new QWidget(tabs);
    QVBoxLayout* lighting_page_layout = new QVBoxLayout(lighting_page);
    QGroupBox* lighting_group = new QGroupBox(QStringLiteral("Motherboard ARGB lighting"), lighting_page);
    QVBoxLayout* lighting_layout = new QVBoxLayout(lighting_group);
    rgb_status_label = new QLabel(rgb_controller.DriverStatus(), lighting_group);
    rgb_status_label->setObjectName(QStringLiteral("mutedLabel"));
    rgb_status_label->setWordWrap(true);
    lighting_layout->addWidget(rgb_status_label);
    QLabel* lighting_help = new QLabel(QStringLiteral(
        "This controls the ASRock addressable-lighting group used by your motherboard-synced Thermalright hub. "
        "The Mjolnir LCD is a separate USB device. Devices in the same lighting group share the selected color. "
        "Plain ARCTIC P12 Pro fans have no LEDs; an A-RGB model would follow the motherboard lighting group."), lighting_group);
    lighting_help->setObjectName(QStringLiteral("mutedLabel"));
    lighting_help->setWordWrap(true);
    lighting_layout->addWidget(lighting_help);
    QHBoxLayout* lighting_setup_row = new QHBoxLayout();
    QPushButton* lighting_check_button = new QPushButton(QStringLiteral("Check controller"), lighting_group);
    lighting_check_button->setObjectName(QStringLiteral("secondaryButton"));
    QPushButton* lighting_install_button = new QPushButton(QStringLiteral("Install one-time driver..."), lighting_group);
    lighting_install_button->setObjectName(QStringLiteral("secondaryButton"));
    lighting_setup_row->addWidget(lighting_check_button);
    lighting_setup_row->addWidget(lighting_install_button);
    lighting_layout->addLayout(lighting_setup_row);
    QGroupBox* color_group = new QGroupBox(QStringLiteral("Static color"), lighting_page);
    QFormLayout* color_form = new QFormLayout(color_group);
    rgb_color_button = new QPushButton(QStringLiteral("Choose color..."), color_group);
    rgb_color_button->setObjectName(QStringLiteral("secondaryButton"));
    UpdateColorButton(rgb_color_button, rgb_selected_color);
    rgb_color_hex_label = new QLabel(rgb_selected_color.name(QColor::HexRgb).toUpper(), color_group);
    color_form->addRow(QStringLiteral("Color"), rgb_color_button);
    color_form->addRow(QStringLiteral("Hex"), rgb_color_hex_label);
    QPushButton* lighting_apply_button = new QPushButton(QStringLiteral("Apply to motherboard ARGB"), color_group);
    color_form->addRow(QString(), lighting_apply_button);
    lighting_page_layout->addWidget(lighting_group);
    lighting_page_layout->addWidget(color_group);
    lighting_page_layout->addStretch();
    tabs->addTab(lighting_page, QStringLiteral("Lighting"));

    controls_layout->addWidget(tabs, 1);
    controls_scroll->setWidget(controls);

    QSettings startup_settings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"), QSettings::NativeFormat);
    start_with_windows_checkbox->setChecked(startup_settings.contains(QStringLiteral("MjolnirVisionStudio")));

    splitter->addWidget(preview);
    splitter->addWidget(controls_scroll);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);
    splitter->setSizes({700, 420});
    root->addWidget(splitter);
    setCentralWidget(central);

    connect(open_button, &QPushButton::clicked, this, &MainWindow::OpenMedia);
    connect(start_button, &QPushButton::clicked, this, &MainWindow::StartScreen);
    connect(stop_button, &QPushButton::clicked, this, &MainWindow::StopScreen);
    connect(refresh_button, &QPushButton::clicked, this, &MainWindow::RefreshDiagnostics);
    connect(&rgb_controller, &AsrockRgbController::statusChanged, this, [this](const QString& status)
    {
        if(rgb_status_label) rgb_status_label->setText(status);
    });
    connect(lighting_check_button, &QPushButton::clicked, this, [this]()
    {
        rgb_status_label->setText(rgb_controller.CheckController());
    });
    connect(lighting_install_button, &QPushButton::clicked, this, [this]()
    {
        rgb_controller.InstallDriver();
    });
    connect(rgb_color_button, &QPushButton::clicked, this, [this]()
    {
        const QColor chosen = QColorDialog::getColor(rgb_selected_color, this, QStringLiteral("Choose ARGB color"));
        if(!chosen.isValid()) return;
        rgb_selected_color = chosen;
        UpdateColorButton(rgb_color_button, rgb_selected_color);
        rgb_color_hex_label->setText(rgb_selected_color.name(QColor::HexRgb).toUpper());
        QSettings settings;
        settings.setValue(QStringLiteral("Lighting/ARGBColor"), rgb_selected_color.name(QColor::HexRgb));
    });
    connect(lighting_apply_button, &QPushButton::clicked, this, [this]()
    {
        QString status;
        rgb_controller.ApplyStaticColor(rgb_selected_color, &status);
        rgb_status_label->setText(status);
    });
    connect(save_config_button, &QPushButton::clicked, this, &MainWindow::SaveConfiguration);
    connect(load_config_button, &QPushButton::clicked, this, &MainWindow::LoadConfiguration);
    connect(start_with_windows_checkbox, &QCheckBox::toggled, this, &MainWindow::OnStartWithWindowsChanged);
    connect(fit_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]()
    {
        media_scale_dirty = true;
        output_dirty = true;
    });
    connect(frame_rate_slider, &QSlider::valueChanged, this, [this](int frames_per_second)
    {
        frame_rate_value_label->setText(QStringLiteral("%1 FPS").arg(frames_per_second));
        device.SetFrameRate(frames_per_second);
        if(ui_timer) ui_timer->setInterval(qMax(50, 1000 / frames_per_second));
    });
    const auto mark_output_dirty = [this]() { output_dirty = true; };
    connect(text_x_slider, &QSlider::valueChanged, this, mark_output_dirty);
    connect(text_y_slider, &QSlider::valueChanged, this, mark_output_dirty);
    connect(font_size_slider, &QSlider::valueChanged, this, mark_output_dirty);
    connect(background_opacity_slider, &QSlider::valueChanged, this, mark_output_dirty);
    connect(outline_width_slider, &QSlider::valueChanged, this, mark_output_dirty);
    connect(corner_radius_slider, &QSlider::valueChanged, this, mark_output_dirty);
    connect(text_padding_slider, &QSlider::valueChanged, this, mark_output_dirty);
    connect(custom_text_edit, &QPlainTextEdit::textChanged, this, mark_output_dirty);
    connect(font_family_combo, &QFontComboBox::currentFontChanged, this, mark_output_dirty);
    connect(text_alignment_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, mark_output_dirty);
    connect(bold_text, &QCheckBox::toggled, this, mark_output_dirty);
    connect(italic_text, &QCheckBox::toggled, this, mark_output_dirty);
    connect(outline_text, &QCheckBox::toggled, this, mark_output_dirty);
    connect(text_color_button, &QPushButton::clicked, this, [this]()
    {
        const QColor selected = QColorDialog::getColor(overlay_text_color, this, QStringLiteral("Overlay text color"));
        if(selected.isValid())
        {
            overlay_text_color = selected;
            text_color_button->setStyleSheet(QStringLiteral("background-color: %1; color: %2;")
                .arg(selected.name(), selected.lightness() < 128 ? QStringLiteral("white") : QStringLiteral("black")));
            output_dirty = true;
        }
    });
    connect(background_color_button, &QPushButton::clicked, this, [this]()
    {
        const QColor selected = QColorDialog::getColor(overlay_background_color, this, QStringLiteral("Overlay background color"));
        if(selected.isValid())
        {
            overlay_background_color = selected;
            background_color_button->setStyleSheet(QStringLiteral("background-color: %1; color: %2;")
                .arg(selected.name(), selected.lightness() < 128 ? QStringLiteral("white") : QStringLiteral("black")));
            output_dirty = true;
        }
    });
    connect(outline_color_button, &QPushButton::clicked, this, [this]()
    {
        const QColor selected = QColorDialog::getColor(overlay_outline_color, this, QStringLiteral("Text outline color"));
        if(selected.isValid())
        {
            overlay_outline_color = selected;
            outline_color_button->setStyleSheet(QStringLiteral("background-color: %1; color: %2;")
                .arg(selected.name(), selected.lightness() < 128 ? QStringLiteral("white") : QStringLiteral("black")));
            output_dirty = true;
        }
    });
    connect(show_cpu_temp, &QCheckBox::toggled, this, mark_output_dirty);
    connect(show_cpu_load, &QCheckBox::toggled, this, mark_output_dirty);
    connect(show_gpu_temp, &QCheckBox::toggled, this, mark_output_dirty);
    connect(show_gpu_load, &QCheckBox::toggled, this, mark_output_dirty);
    connect(show_ram, &QCheckBox::toggled, this, mark_output_dirty);
    connect(show_gpu_memory, &QCheckBox::toggled, this, mark_output_dirty);
    connect(show_clock, &QCheckBox::toggled, this, mark_output_dirty);
    connect(rotate_180_checkbox, &QCheckBox::toggled, this, mark_output_dirty);

    tray_icon = new QSystemTrayIcon(style()->standardIcon(QStyle::SP_ComputerIcon), this);
    tray_icon->setToolTip(QStringLiteral("Mjolnir Vision Studio"));
    QMenu* tray_menu = new QMenu(this);
    QAction* show_action = tray_menu->addAction(QStringLiteral("Open Mjolnir Vision Studio"));
    tray_menu->addSeparator();
    QAction* start_action = tray_menu->addAction(QStringLiteral("Start Screen"));
    QAction* stop_action = tray_menu->addAction(QStringLiteral("Stop Screen"));
    tray_menu->addSeparator();
    QAction* quit_action = tray_menu->addAction(QStringLiteral("Quit"));
    connect(show_action, &QAction::triggered, this, [this]()
    {
        showNormal();
        raise();
        activateWindow();
    });
    connect(start_action, &QAction::triggered, this, &MainWindow::StartScreen);
    connect(stop_action, &QAction::triggered, this, &MainWindow::StopScreen);
    connect(quit_action, &QAction::triggered, this, [this]()
    {
        quit_requested = true;
        qApp->quit();
    });
    tray_icon->setContextMenu(tray_menu);
    connect(tray_icon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason)
    {
        if(reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
        {
            showNormal();
            raise();
            activateWindow();
        }
    });
    tray_icon->show();
}

void MainWindow::OpenMedia()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Open media"), QString(),
        QStringLiteral("Images and animations (*.gif *.png *.jpg *.jpeg *.bmp *.webp);;All files (*.*)"));
    if(path.isEmpty()) return;
    LoadMedia(path);
}

bool MainWindow::LoadMedia(const QString& path)
{
    if(movie)
    {
        movie->stop();
        delete movie;
        movie = nullptr;
    }
    std::unique_ptr<QImageReader> new_reader(new QImageReader(path));
    new_reader->setAutoTransform(true);
    QImage first = new_reader->read();
    if(first.isNull())
    {
        SetUiStatus(QStringLiteral("Could not open that image or GIF."));
        return false;
    }

    const int frame_count = new_reader->imageCount();
    animated = new_reader->supportsAnimation() && frame_count != 1;
    if(animated)
    {
        QMovie* new_movie = new QMovie(path, QByteArray(), this);
        new_movie->setCacheMode(QMovie::CacheNone);
        if(!new_movie->isValid())
        {
            delete new_movie;
            animated = false;
            reader = std::move(new_reader);
        }
        else
        {
            movie = new_movie;
            reader.reset();
            connect(movie, &QMovie::frameChanged, this, [this](int)
            {
                if(!movie) return;
                const QImage frame = movie->currentImage();
                if(!frame.isNull())
                {
                    media_frame = frame;
                    media_scale_dirty = true;
                }
            });
            connect(movie, &QMovie::finished, this, [this]()
            {
                if(movie) movie->start();
            });
            movie->start();
        }
    }
    else
    {
        reader = std::move(new_reader);
    }
    media_path = path;
    media_frame = first;
    media_scale_dirty = true;
    output_dirty = true;
    media_name->setText(QFileInfo(path).fileName() + (animated ? QStringLiteral("  •  animated GIF") : QString()));
    SetUiStatus(QStringLiteral("Loaded %1 × %2 image%3.").arg(first.width()).arg(first.height()).arg(animated ? QStringLiteral(" (animated)") : QString()));
    Tick();
    return true;
}

void MainWindow::SaveConfiguration()
{
    QString suggested_path = last_config_path;
    if(suggested_path.isEmpty())
    {
        const QString config_dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        QDir().mkpath(config_dir);
        suggested_path = QDir(config_dir).filePath(QStringLiteral("MjolnirVisionStudio.ini"));
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Save configuration"), suggested_path,
        QStringLiteral("Mjolnir Vision config (*.ini)"));
    if(path.isEmpty()) return;
    QString config_path = path;
    if(QFileInfo(config_path).suffix().isEmpty()) config_path += QStringLiteral(".ini");
    if(SaveConfigurationToPath(config_path, true))
    {
        SetUiStatus(QStringLiteral("Configuration saved. It will load the next time you open the app."));
    }
}

void MainWindow::LoadConfiguration()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Load configuration"), last_config_path,
        QStringLiteral("Mjolnir Vision config (*.ini);;All files (*.*)"));
    if(path.isEmpty()) return;
    if(LoadConfigurationFromPath(path))
    {
        QSettings app_settings;
        app_settings.setValue(QStringLiteral("lastConfigPath"), QFileInfo(path).absoluteFilePath());
        app_settings.sync();
        last_config_path = QFileInfo(path).absoluteFilePath();
        SetUiStatus(QStringLiteral("Configuration loaded. It will load automatically next time."));
    }
}

bool MainWindow::SaveConfigurationToPath(const QString& path, bool remember_path)
{
    QSettings config(path, QSettings::IniFormat);
    config.clear();
    config.setValue(QStringLiteral("version"), 2);
    config.setValue(QStringLiteral("media/path"), media_path);
    config.setValue(QStringLiteral("display/showCpuTemperature"), show_cpu_temp->isChecked());
    config.setValue(QStringLiteral("display/showCpuLoad"), show_cpu_load->isChecked());
    config.setValue(QStringLiteral("display/showGpuTemperature"), show_gpu_temp->isChecked());
    config.setValue(QStringLiteral("display/showGpuLoad"), show_gpu_load->isChecked());
    config.setValue(QStringLiteral("display/showRam"), show_ram->isChecked());
    config.setValue(QStringLiteral("display/showGpuMemory"), show_gpu_memory->isChecked());
    config.setValue(QStringLiteral("display/showClock"), show_clock->isChecked());
    config.setValue(QStringLiteral("display/rotate180"), rotate_180_checkbox->isChecked());
    config.setValue(QStringLiteral("display/fitMode"), fit_combo->currentIndex());
    config.setValue(QStringLiteral("display/frameRateFps"), frame_rate_slider->value());
    config.setValue(QStringLiteral("overlay/x"), text_x_slider->value());
    config.setValue(QStringLiteral("overlay/y"), text_y_slider->value());
    config.setValue(QStringLiteral("overlay/size"), font_size_slider->value());
    config.setValue(QStringLiteral("overlay/fontFamily"), font_family_combo->currentFont().family());
    config.setValue(QStringLiteral("overlay/bold"), bold_text->isChecked());
    config.setValue(QStringLiteral("overlay/italic"), italic_text->isChecked());
    config.setValue(QStringLiteral("overlay/textColor"), overlay_text_color.name(QColor::HexArgb));
    config.setValue(QStringLiteral("overlay/alignment"), text_alignment_combo->currentIndex());
    config.setValue(QStringLiteral("overlay/outlineEnabled"), outline_text->isChecked());
    config.setValue(QStringLiteral("overlay/outlineColor"), overlay_outline_color.name(QColor::HexArgb));
    config.setValue(QStringLiteral("overlay/outlineWidth"), outline_width_slider->value());
    config.setValue(QStringLiteral("overlay/backgroundColor"), overlay_background_color.name(QColor::HexArgb));
    config.setValue(QStringLiteral("overlay/backgroundOpacity"), background_opacity_slider->value());
    config.setValue(QStringLiteral("overlay/cornerRadius"), corner_radius_slider->value());
    config.setValue(QStringLiteral("overlay/padding"), text_padding_slider->value());
    config.setValue(QStringLiteral("overlay/customText"), custom_text_edit->toPlainText());
    config.sync();
    if(config.status() != QSettings::NoError)
    {
        QMessageBox::warning(this, QStringLiteral("Save failed"), QStringLiteral("Could not write the config file."));
        return false;
    }
    if(remember_path)
    {
        QSettings app_settings;
        last_config_path = QFileInfo(path).absoluteFilePath();
        app_settings.setValue(QStringLiteral("lastConfigPath"), last_config_path);
        app_settings.sync();
        if(app_settings.status() != QSettings::NoError)
        {
            QMessageBox::warning(this, QStringLiteral("Saved"), QStringLiteral("The config file was saved, but its path could not be remembered for startup."));
        }
    }
    return true;
}

bool MainWindow::LoadConfigurationFromPath(const QString& path)
{
    if(!QFileInfo::exists(path))
    {
        SetUiStatus(QStringLiteral("The saved config or one of its files could not be found."));
        return false;
    }
    QSettings config(path, QSettings::IniFormat);
    if(config.status() != QSettings::NoError)
    {
        QMessageBox::warning(this, QStringLiteral("Load failed"), QStringLiteral("Could not read that config file."));
        return false;
    }
    show_cpu_temp->setChecked(config.value(QStringLiteral("display/showCpuTemperature"), true).toBool());
    show_cpu_load->setChecked(config.value(QStringLiteral("display/showCpuLoad"), true).toBool());
    show_gpu_temp->setChecked(config.value(QStringLiteral("display/showGpuTemperature"), true).toBool());
    show_gpu_load->setChecked(config.value(QStringLiteral("display/showGpuLoad"), true).toBool());
    show_ram->setChecked(config.value(QStringLiteral("display/showRam"), false).toBool());
    show_gpu_memory->setChecked(config.value(QStringLiteral("display/showGpuMemory"), false).toBool());
    show_clock->setChecked(config.value(QStringLiteral("display/showClock"), true).toBool());
    rotate_180_checkbox->setChecked(config.value(QStringLiteral("display/rotate180"), false).toBool());
    fit_combo->setCurrentIndex(qBound(0, config.value(QStringLiteral("display/fitMode"), 1).toInt(), fit_combo->count() - 1));
    frame_rate_slider->setValue(qBound(1, config.value(QStringLiteral("display/frameRateFps"), 5).toInt(), 20));
    text_x_slider->setValue(config.value(QStringLiteral("overlay/x"), 4).toInt());
    text_y_slider->setValue(config.value(QStringLiteral("overlay/y"), 4).toInt());
    font_size_slider->setValue(config.value(QStringLiteral("overlay/size"), 34).toInt());
    font_family_combo->setCurrentFont(QFont(config.value(QStringLiteral("overlay/fontFamily"), QStringLiteral("Segoe UI")).toString()));
    bold_text->setChecked(config.value(QStringLiteral("overlay/bold"), true).toBool());
    italic_text->setChecked(config.value(QStringLiteral("overlay/italic"), false).toBool());
    text_alignment_combo->setCurrentIndex(qBound(0, config.value(QStringLiteral("overlay/alignment"), 0).toInt(), text_alignment_combo->count() - 1));
    outline_text->setChecked(config.value(QStringLiteral("overlay/outlineEnabled"), false).toBool());
    outline_width_slider->setValue(config.value(QStringLiteral("overlay/outlineWidth"), 2).toInt());
    background_opacity_slider->setValue(config.value(QStringLiteral("overlay/backgroundOpacity"), 170).toInt());
    corner_radius_slider->setValue(config.value(QStringLiteral("overlay/cornerRadius"), 12).toInt());
    text_padding_slider->setValue(config.value(QStringLiteral("overlay/padding"), 17).toInt());
    custom_text_edit->setPlainText(config.value(QStringLiteral("overlay/customText")).toString());

    const QColor text_color(config.value(QStringLiteral("overlay/textColor"), QStringLiteral("#ffffffff")).toString());
    const QColor background_color(config.value(QStringLiteral("overlay/backgroundColor"), QStringLiteral("#ff000000")).toString());
    const QColor outline_color(config.value(QStringLiteral("overlay/outlineColor"), QStringLiteral("#ff000000")).toString());
    if(text_color.isValid()) overlay_text_color = text_color;
    if(background_color.isValid()) overlay_background_color = background_color;
    if(outline_color.isValid()) overlay_outline_color = outline_color;
    UpdateColorButton(text_color_button, overlay_text_color);
    UpdateColorButton(background_color_button, overlay_background_color);
    UpdateColorButton(outline_color_button, overlay_outline_color);

    if(movie)
    {
        movie->stop();
        delete movie;
        movie = nullptr;
    }
    reader.reset();
    media_frame = QImage();
    scaled_media_frame = QImage();
    composed_frame = QImage();
    media_path.clear();
    animated = false;
    media_name->setText(QStringLiteral("No file selected"));
    output_dirty = true;
    media_scale_dirty = true;
    const QString saved_media_path = config.value(QStringLiteral("media/path")).toString();
    if(!saved_media_path.isEmpty() && !LoadMedia(saved_media_path)) return false;
    Tick();
    return true;
}

void MainWindow::LoadLastConfiguration()
{
    QSettings app_settings;
    last_config_path = app_settings.value(QStringLiteral("lastConfigPath")).toString();
    if(!last_config_path.isEmpty() && QFileInfo::exists(last_config_path))
    {
        LoadConfigurationFromPath(last_config_path);
    }
}

void MainWindow::UpdateColorButton(QPushButton* button, const QColor& color)
{
    const QString foreground = color.lightness() < 128 ? QStringLiteral("white") : QStringLiteral("black");
    button->setStyleSheet(QStringLiteral("background-color: %1; color: %2;").arg(color.name(), foreground));
}

void MainWindow::OnStartWithWindowsChanged(bool enabled)
{
    QSettings startup_settings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"), QSettings::NativeFormat);
    if(enabled)
    {
        QString config_path = last_config_path;
        if(config_path.isEmpty())
        {
            const QString config_dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
            QDir().mkpath(config_dir);
            config_path = QDir(config_dir).filePath(QStringLiteral("MjolnirVisionStudio.ini"));
        }
        if(!SaveConfigurationToPath(config_path, true))
        {
            start_with_windows_checkbox->blockSignals(true);
            start_with_windows_checkbox->setChecked(false);
            start_with_windows_checkbox->blockSignals(false);
            return;
        }
        const QString command = QStringLiteral("\"%1\" --start-screen --minimize-to-tray")
            .arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
        startup_settings.setValue(QStringLiteral("MjolnirVisionStudio"), command);
    }
    else
    {
        startup_settings.remove(QStringLiteral("MjolnirVisionStudio"));
    }
    startup_settings.sync();
    if(startup_settings.status() != QSettings::NoError)
    {
        start_with_windows_checkbox->blockSignals(true);
        start_with_windows_checkbox->setChecked(!enabled);
        start_with_windows_checkbox->blockSignals(false);
        SetUiStatus(QStringLiteral("Windows startup setting could not be changed."));
        return;
    }
    SetUiStatus(enabled ? QStringLiteral("Mjolnir Vision will start with Windows using the saved config.")
                        : QStringLiteral("Mjolnir Vision will no longer start with Windows."));
}

void MainWindow::RefreshStartupRegistration()
{
    if(!start_with_windows_checkbox->isChecked()) return;
    QSettings startup_settings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"), QSettings::NativeFormat);
    const QString command = QStringLiteral("\"%1\" --start-screen --minimize-to-tray")
        .arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
    startup_settings.setValue(QStringLiteral("MjolnirVisionStudio"), command);
    startup_settings.sync();
}

void MainWindow::RetryStartupScreen()
{
    if(!startup_screen_pending)
    {
        startup_retry_timer->stop();
        return;
    }
    const QString status = device.Status();
    if(status.startsWith(QStringLiteral("Connected"), Qt::CaseInsensitive))
    {
        startup_screen_pending = false;
        startup_retry_timer->stop();
        return;
    }
    if(status.startsWith(QStringLiteral("Connecting"), Qt::CaseInsensitive)) return;
    if(startup_retry_count >= 12)
    {
        startup_screen_pending = false;
        startup_retry_timer->stop();
        SetUiStatus(QStringLiteral("Could not connect to Mjolnir Vision after several startup attempts."));
        return;
    }
    ++startup_retry_count;
    device.Stop();
    device.SetFrame(ComposeFrame());
    device.Start();
}

void MainWindow::StartScreen()
{
    if(media_frame.isNull())
    {
        SetUiStatus(QStringLiteral("Open an image or GIF first."));
        return;
    }
    device.SetFrame(ComposeFrame());
    device.Start();
    start_button->setEnabled(false);
    stop_button->setEnabled(true);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if(!quit_requested && tray_icon && tray_icon->isVisible())
    {
        hide();
        event->ignore();
        tray_icon->showMessage(QStringLiteral("Mjolnir Vision Studio"),
            QStringLiteral("Still running in the system tray."), QSystemTrayIcon::Information, 2500);
        return;
    }
    event->accept();
}

void MainWindow::StopScreen()
{
    device.Stop();
    start_button->setEnabled(true);
    stop_button->setEnabled(false);
}

void MainWindow::RefreshDiagnostics()
{
    refresh_diagnostics_requested = true;
    sensor_condition.notify_one();
    sensor_status->setText(QStringLiteral("Refreshing built-in diagnostics..."));
}

void MainWindow::SensorLoop()
{
    BuiltInDiagnosticsReader reader_instance;
    while(!sensor_stop)
    {
        refresh_diagnostics_requested.exchange(false);
        ThermalrightSystemMetrics current;
        reader_instance.TryRead(current);
        {
            std::lock_guard<std::mutex> lock(sensor_mutex);
            metrics = current;
        }
        diagnostics_updated = true;
        std::unique_lock<std::mutex> wait_lock(sensor_wait_mutex);
        sensor_condition.wait_for(wait_lock, std::chrono::seconds(1), [this]()
        {
            return sensor_stop.load() || refresh_diagnostics_requested.load();
        });
    }
}

void MainWindow::ApplyDiagnostics()
{
    if(!diagnostics_updated.exchange(false)) return;
    ThermalrightSystemMetrics current;
    {
        std::lock_guard<std::mutex> lock(sensor_mutex);
        current = metrics;
    }

    cpu_temp_value->setText(Metric(current.cpu_temp_c, current.cpu_temp_valid, QStringLiteral(" C")));
    cpu_load_value->setText(Metric(current.cpu_load_pct, current.cpu_load_valid, QStringLiteral("%")));
    gpu_temp_value->setText(Metric(current.gpu_temp_c, current.gpu_temp_valid, QStringLiteral(" C")));
    gpu_load_value->setText(Metric(current.gpu_load_pct, current.gpu_load_valid, QStringLiteral("%")));
    ram_usage_value->setText(MemoryMetric(current.ram_used_bytes, current.ram_total_bytes, current.ram_valid));
    gpu_memory_value->setText(MemoryMetric(current.gpu_memory_used_bytes, current.gpu_memory_total_bytes, current.gpu_memory_valid));

    QStringList available;
    if(current.cpu_temp_valid) available << QStringLiteral("CPU temperature");
    if(current.cpu_load_valid) available << QStringLiteral("CPU usage");
    if(current.gpu_temp_valid) available << QStringLiteral("GPU temperature");
    if(current.gpu_load_valid) available << QStringLiteral("GPU load");
    if(current.ram_valid) available << QStringLiteral("system memory");
    if(current.gpu_memory_valid) available << QStringLiteral("GPU memory");
    QStringList notes;
    if(!current.cpu_temp_valid)
    {
        notes << QStringLiteral("CPU temperature is not exposed by this PC's firmware to Windows.");
    }
    if(!current.gpu_temp_valid && !current.gpu_load_valid)
    {
        notes << QStringLiteral("GPU telemetry is unavailable from the graphics driver and Windows counters.");
    }
    else if(!current.gpu_temp_valid)
    {
        notes << QStringLiteral("GPU temperature may not be exposed by this graphics adapter.");
    }
    QString status = available.isEmpty()
        ? QStringLiteral("Waiting for Windows and graphics-driver readings.")
        : QStringLiteral("Reading: %1.").arg(available.join(QStringLiteral("  ·  ")));
    if(!notes.isEmpty()) status += QStringLiteral("\n%1").arg(notes.join(QLatin1Char('\n')));
    sensor_status->setText(status);
}

QString MainWindow::OverlayText() const
{
    ThermalrightSystemMetrics current;
    {
        std::lock_guard<std::mutex> lock(sensor_mutex);
        current = metrics;
    }
    QString custom_text = custom_text_edit->toPlainText();
    if(!custom_text.trimmed().isEmpty())
    {
        QStringList output_lines;
        const QStringList input_lines = custom_text.split(QLatin1Char('\n'));
        for(QString line : input_lines)
        {
            const bool has_cpu_temp = line.contains(QStringLiteral("{cpu_temp}"));
            const bool has_cpu_load = line.contains(QStringLiteral("{cpu_load}"));
            const bool has_gpu_temp = line.contains(QStringLiteral("{gpu_temp}"));
            const bool has_gpu_load = line.contains(QStringLiteral("{gpu_load}"));
            const bool has_ram = line.contains(QStringLiteral("{ram_usage}"));
            const bool has_gpu_memory = line.contains(QStringLiteral("{gpu_memory}"));
            const bool has_clock = line.contains(QStringLiteral("{clock}"));
            const bool has_diagnostic = has_cpu_temp || has_cpu_load || has_gpu_temp || has_gpu_load || has_ram || has_gpu_memory || has_clock;
            const bool has_enabled_diagnostic = (has_cpu_temp && show_cpu_temp->isChecked())
                || (has_cpu_load && show_cpu_load->isChecked())
                || (has_gpu_temp && show_gpu_temp->isChecked())
                || (has_gpu_load && show_gpu_load->isChecked())
                || (has_ram && show_ram->isChecked())
                || (has_gpu_memory && show_gpu_memory->isChecked())
                || (has_clock && show_clock->isChecked());
            if(has_diagnostic && !has_enabled_diagnostic) continue;

            line.replace(QStringLiteral("{cpu_temp}"), show_cpu_temp->isChecked() ? Metric(current.cpu_temp_c, current.cpu_temp_valid, QStringLiteral("")) : QString());
            line.replace(QStringLiteral("{cpu_load}"), show_cpu_load->isChecked() ? Metric(current.cpu_load_pct, current.cpu_load_valid, QStringLiteral("")) : QString());
            line.replace(QStringLiteral("{gpu_temp}"), show_gpu_temp->isChecked() ? Metric(current.gpu_temp_c, current.gpu_temp_valid, QStringLiteral("")) : QString());
            line.replace(QStringLiteral("{gpu_load}"), show_gpu_load->isChecked() ? Metric(current.gpu_load_pct, current.gpu_load_valid, QStringLiteral("")) : QString());
            line.replace(QStringLiteral("{ram_usage}"), show_ram->isChecked() ? MemoryMetric(current.ram_used_bytes, current.ram_total_bytes, current.ram_valid) : QString());
            line.replace(QStringLiteral("{gpu_memory}"), show_gpu_memory->isChecked() ? MemoryMetric(current.gpu_memory_used_bytes, current.gpu_memory_total_bytes, current.gpu_memory_valid) : QString());
            line.replace(QStringLiteral("{clock}"), show_clock->isChecked()
                ? QDateTime::currentDateTime().toString(QStringLiteral("ddd  MMM d   hh:mm:ss")) : QString());
            output_lines << line;
        }
        return output_lines.join(QLatin1Char('\n'));
    }

    QStringList lines;
    if(show_cpu_temp->isChecked()) lines << QStringLiteral("CPU TEMP  %1").arg(Metric(current.cpu_temp_c, current.cpu_temp_valid, QStringLiteral(" C")));
    if(show_cpu_load->isChecked()) lines << QStringLiteral("CPU USAGE  %1").arg(Metric(current.cpu_load_pct, current.cpu_load_valid, QStringLiteral("%")));
    if(show_gpu_temp->isChecked()) lines << QStringLiteral("GPU TEMP  %1").arg(Metric(current.gpu_temp_c, current.gpu_temp_valid, QStringLiteral(" C")));
    if(show_gpu_load->isChecked()) lines << QStringLiteral("GPU USAGE  %1").arg(Metric(current.gpu_load_pct, current.gpu_load_valid, QStringLiteral("%")));
    if(show_ram->isChecked()) lines << QStringLiteral("RAM  %1").arg(MemoryMetric(current.ram_used_bytes, current.ram_total_bytes, current.ram_valid));
    if(show_gpu_memory->isChecked()) lines << QStringLiteral("GPU MEM  %1").arg(MemoryMetric(current.gpu_memory_used_bytes, current.gpu_memory_total_bytes, current.gpu_memory_valid));
    if(show_clock->isChecked())
    {
        lines << QDateTime::currentDateTime().toString(QStringLiteral("ddd  MMM d   hh:mm:ss"));
    }
    return lines.join(QLatin1Char('\n'));
}

QImage MainWindow::ComposeFrame()
{
    const QSize size = device.Resolution();
    if(media_scale_dirty || scaled_media_size != size)
    {
        QImage base(size, QImage::Format_RGB32);
        base.fill(QColor(4, 8, 15));
        if(!media_frame.isNull())
        {
            const Qt::AspectRatioMode mode = fit_combo->currentIndex() == 0
                ? Qt::KeepAspectRatio : Qt::KeepAspectRatioByExpanding;
            const Qt::TransformationMode quality = animated ? Qt::FastTransformation : Qt::SmoothTransformation;
            const QImage scaled = media_frame.scaled(size, mode, quality);
            if(fit_combo->currentIndex() == 0)
            {
                QPainter painter(&base);
                painter.drawImage((size.width() - scaled.width()) / 2, (size.height() - scaled.height()) / 2, scaled);
            }
            else
            {
                const int x = (scaled.width() - size.width()) / 2;
                const int y = (scaled.height() - size.height()) / 2;
                base = scaled.copy(x, y, size.width(), size.height());
            }
        }
        scaled_media_frame = base;
        scaled_media_size = size;
        media_scale_dirty = false;
    }

    QImage canvas = scaled_media_frame;

    const QString text = OverlayText();
    if(!text.isEmpty())
    {
        QPainter painter(&canvas);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QFont font = font_family_combo->currentFont();
        font.setPixelSize(font_size_slider->value());
        font.setBold(bold_text->isChecked());
        font.setItalic(italic_text->isChecked());
        painter.setFont(font);
        QFontMetrics fm(font);
        const QRect text_bounds = fm.boundingRect(QRect(0, 0, size.width() - 64, size.height() - 64),
                                                    Qt::AlignLeft | Qt::TextWordWrap, text);
        const int padding = text_padding_slider->value();
        const int box_width = qMin(size.width() - 40, text_bounds.width() + padding * 2);
        const int box_height = text_bounds.height() + padding * 2;
        const int max_x = qMax(0, size.width() - box_width);
        const int max_y = qMax(0, size.height() - box_height);
        QRect box(text_x_slider->value() * max_x / 100,
                  text_y_slider->value() * max_y / 100, box_width, box_height);
        painter.setPen(Qt::NoPen);
        QColor background = overlay_background_color;
        background.setAlpha(background_opacity_slider->value());
        painter.setBrush(background);
        painter.drawRoundedRect(box, corner_radius_slider->value(), corner_radius_slider->value());
        const QRect text_rect = box.adjusted(padding, padding, -padding, -padding);
        Qt::Alignment alignment = Qt::AlignLeft;
        if(text_alignment_combo->currentIndex() == 1) alignment = Qt::AlignHCenter;
        if(text_alignment_combo->currentIndex() == 2) alignment = Qt::AlignRight;
        const int text_flags = static_cast<int>(alignment) | static_cast<int>(Qt::AlignVCenter)
                             | static_cast<int>(Qt::TextWordWrap);
        if(outline_text->isChecked())
        {
            QPainterPath glyphs;
            const QStringList lines = text.split(QLatin1Char('\n'));
            const int line_height = fm.lineSpacing();
            const int total_height = line_height * lines.size();
            int baseline = text_rect.top() + qMax(fm.ascent(), (text_rect.height() - total_height) / 2 + fm.ascent());
            for(const QString& line : lines)
            {
                const int line_width = fm.horizontalAdvance(line);
                int x = text_rect.left();
                if(text_alignment_combo->currentIndex() == 1) x += (text_rect.width() - line_width) / 2;
                if(text_alignment_combo->currentIndex() == 2) x += text_rect.width() - line_width;
                glyphs.addText(x, baseline, font, line);
                baseline += line_height;
            }
            QPen outline_pen(overlay_outline_color, outline_width_slider->value() * 2.0,
                             Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setBrush(overlay_text_color);
            painter.setPen(outline_pen);
            painter.drawPath(glyphs);
        }
        else
        {
            painter.setPen(overlay_text_color);
            painter.drawText(text_rect, text_flags, text);
        }
    }
    if(rotate_180_checkbox->isChecked()) canvas = canvas.transformed(QTransform().rotate(180), Qt::FastTransformation);
    return canvas;
}

void MainWindow::Tick()
{
    ApplyDiagnostics();
    if(media_frame.isNull()) return;
    const QString overlay_text = OverlayText();
    const bool content_changed = output_dirty || media_scale_dirty || overlay_text != last_overlay_text;
    if(content_changed)
    {
        composed_frame = ComposeFrame();
        last_overlay_text = overlay_text;
        output_dirty = false;
        device.SetFrame(composed_frame);
    }
    // Fit the 20:9 panel inside the preview bounds without distortion.
    const QSize current_preview_size = preview_image->size();
    if(!composed_frame.isNull() && (content_changed || current_preview_size != last_preview_size))
    {
        preview_image->setPixmap(QPixmap::fromImage(composed_frame).scaled(preview_image->size(), Qt::KeepAspectRatio, Qt::FastTransformation));
        last_preview_size = current_preview_size;
    }
    const QString status = device.Status();
    if(status != last_device_status)
    {
        device_status->setText(status);
        last_device_status = status;
    }
    const bool running = status.startsWith(QStringLiteral("Connecting"), Qt::CaseInsensitive)
                      || status.startsWith(QStringLiteral("Connected"), Qt::CaseInsensitive);
    if(start_button->isEnabled() == running) start_button->setEnabled(!running);
    if(stop_button->isEnabled() != running) stop_button->setEnabled(running);
}

void MainWindow::SetUiStatus(const QString& text)
{
    statusBar()->showMessage(text, 5000);
}
