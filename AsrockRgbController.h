#pragma once
#include <QObject>
#include <QColor>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QString>

class AsrockRgbController : public QObject
{
    Q_OBJECT
public:
    explicit AsrockRgbController(QObject* parent = nullptr);
    QString DriverStatus() const;
    QString CheckController();
    bool ApplyStaticColor(const QColor& color, QString* status = nullptr);
    void InstallDriver();
signals:
    void statusChanged(const QString& status);
private:
    QString PawnIoLibraryPath() const;
    QString ModulePath() const;
    QNetworkAccessManager* network;
    QNetworkReply* download_reply;
};
