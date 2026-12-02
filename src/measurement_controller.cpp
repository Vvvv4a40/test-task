#include "measurement_controller.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QVariantMap>

#include <algorithm>
#include <filesystem>

using namespace std;

namespace {

filesystem::path toFilesystemPath(const QString& localPath)
{
#ifdef _WIN32
    return filesystem::path(localPath.toStdWString());
#else
    return filesystem::path(localPath.toStdString());
#endif
}

} // namespace

TouchstoneController::TouchstoneController(QObject* parent)
    : QObject(parent)
    , m_statusMessage(tr("Файл не загружен"))
{
}

QVariantList TouchstoneController::points() const
{
    return m_points;
}

QString TouchstoneController::fileName() const
{
    return m_fileName;
}

QString TouchstoneController::statusMessage() const
{
    return m_statusMessage;
}

QString TouchstoneController::errorMessage() const
{
    return m_errorMessage;
}

int TouchstoneController::pointCount() const
{
    return m_points.size();
}

double TouchstoneController::minFrequency() const
{
    return m_minFrequency;
}

double TouchstoneController::maxFrequency() const
{
    return m_maxFrequency;
}

double TouchstoneController::minLogMag() const
{
    return m_minLogMag;
}

double TouchstoneController::maxLogMag() const
{
    return m_maxLogMag;
}

bool TouchstoneController::loadFile(const QUrl& fileUrl)
{
    const QString localPath = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : fileUrl.toString();
    if (localPath.isEmpty()) {
        clearMeasurements();
        setError(tr("Не выбран файл для загрузки."));
        return false;
    }

    const touchstone::ParseResult result = touchstone::parseFile(toFilesystemPath(localPath));
    if (!result.ok()) {
        clearMeasurements();
        setError(QString::fromStdString(result.error));
        setStatusMessage(tr("Ошибка загрузки"));
        return false;
    }

    publishMeasurements(localPath, result);
    return true;
}

void TouchstoneController::openFileDialog()
{
    const QString filter = tr("Touchstone (*.s1p *.s2p *.s3p *.s4p *.s5p *.snp *.txt);;Все файлы (*.*)");
    const QString localPath = QFileDialog::getOpenFileName(nullptr,
                                                           tr("Открыть Touchstone"),
                                                           QDir::homePath(),
                                                           filter);
    if (!localPath.isEmpty()) {
        loadFile(QUrl::fromLocalFile(localPath));
    }
}

void TouchstoneController::clearMeasurements()
{
    m_points.clear();
    m_fileName.clear();
    m_minFrequency = 0.0;
    m_maxFrequency = 0.0;
    m_minLogMag = 0.0;
    m_maxLogMag = 0.0;

    emit pointsChanged();
    emit boundsChanged();
    emit fileNameChanged();
}

void TouchstoneController::publishMeasurements(const QString& localPath, const touchstone::ParseResult& result)
{
    m_points.clear();
    m_points.reserve(static_cast<int>(result.points.size()));

    m_minFrequency = result.points.front().frequencyHz;
    m_maxFrequency = result.points.front().frequencyHz;
    m_minLogMag = result.points.front().logMagDb;
    m_maxLogMag = result.points.front().logMagDb;

    for (const touchstone::MeasurementPoint& point : result.points) {
        QVariantMap item;
        item.insert(QStringLiteral("frequency"), point.frequencyHz);
        item.insert(QStringLiteral("real"), point.real);
        item.insert(QStringLiteral("imag"), point.imag);
        item.insert(QStringLiteral("logMag"), point.logMagDb);
        m_points.push_back(item);

        m_minFrequency = min(m_minFrequency, point.frequencyHz);
        m_maxFrequency = max(m_maxFrequency, point.frequencyHz);
        m_minLogMag = min(m_minLogMag, point.logMagDb);
        m_maxLogMag = max(m_maxLogMag, point.logMagDb);
    }

    m_fileName = QFileInfo(localPath).fileName();
    m_errorMessage.clear();
    m_statusMessage = tr("Загружено %1 точек").arg(m_points.size());

    emit pointsChanged();
    emit boundsChanged();
    emit fileNameChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
}

void TouchstoneController::setError(const QString& message)
{
    if (m_errorMessage == message) {
        return;
    }

    m_errorMessage = message;
    emit errorMessageChanged();
}

void TouchstoneController::setStatusMessage(const QString& message)
{
    if (m_statusMessage == message) {
        return;
    }

    m_statusMessage = message;
    emit statusMessageChanged();
}

