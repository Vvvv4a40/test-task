#pragma once

#include "touchstone_parser.h"

#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>

class TouchstoneController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList points READ points NOTIFY pointsChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY fileNameChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointsChanged)
    Q_PROPERTY(double minFrequency READ minFrequency NOTIFY boundsChanged)
    Q_PROPERTY(double maxFrequency READ maxFrequency NOTIFY boundsChanged)
    Q_PROPERTY(double minLogMag READ minLogMag NOTIFY boundsChanged)
    Q_PROPERTY(double maxLogMag READ maxLogMag NOTIFY boundsChanged)

public:
    explicit TouchstoneController(QObject* parent = nullptr);

    QVariantList points() const;
    QString fileName() const;
    QString statusMessage() const;
    QString errorMessage() const;
    int pointCount() const;
    double minFrequency() const;
    double maxFrequency() const;
    double minLogMag() const;
    double maxLogMag() const;

    Q_INVOKABLE bool loadFile(const QUrl& fileUrl);
    Q_INVOKABLE void openFileDialog();

signals:
    void pointsChanged();
    void boundsChanged();
    void fileNameChanged();
    void statusMessageChanged();
    void errorMessageChanged();

private:
    void clearMeasurements();
    void publishMeasurements(const QString& localPath, const touchstone::ParseResult& result);
    void setError(const QString& message);
    void setStatusMessage(const QString& message);

    QVariantList m_points;
    QString m_fileName;
    QString m_statusMessage;
    QString m_errorMessage;
    double m_minFrequency = 0.0;
    double m_maxFrequency = 0.0;
    double m_minLogMag = 0.0;
    double m_maxLogMag = 0.0;
};
