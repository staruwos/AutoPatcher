#ifndef AUTOPATCHER_H
#define AUTOPATCHER_H

#include <QWidget>
#include <QMouseEvent>
#include <QPoint>
#include <QNetworkAccessManager>
#include <QNetworkReply>

namespace Ui {
class AutoPatcher;
}

class AutoPatcher : public QWidget
{
    Q_OBJECT

public:
    explicit AutoPatcher(QWidget *parent = nullptr);
    ~AutoPatcher();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

public:
    void checkForUpdates();

private:
    QString getCurrentVersion();


private slots:
    void onVersionCheckFinished();
    void onDownloadProgress(qint64 bytesRead, qint64 totalBytes);
    void onDownloadFinished();

private:
    // UI
    Ui::AutoPatcher *ui;
    QPoint m_dragPosition;

    QNetworkAccessManager *manager;
    QNetworkReply *reply;

    // Configuration
    const QString serverVersionUrl = "https://julionico.page.gd/auto_patcher/version.json"; // Change this
    const QString versionFilePath = "version.dat";

    QString currentLocalVersion;
    QString downloadUrl;
};


#endif // AUTOPATCHER_H
