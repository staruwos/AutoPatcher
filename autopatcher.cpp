#include "autopatcher.h"
#include "ui_autopatcher.h" // <--- AUTO-GENERATED HEADER
#include "UnzipHelper.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDir>
#include <QCoreApplication>
#include <QMessageBox>
#include <QFile>
#include <QDataStream>


AutoPatcher::AutoPatcher(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::AutoPatcher)
{
    ui->setupUi(this);

    // MAKE IT FRAMELESS
    // Remove the OS title bar
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);

    // Enable transparent background (so rounded corners work)
    setAttribute(Qt::WA_TranslucentBackground);

    // Network setup remains the same
    manager = new QNetworkAccessManager(this);

    // Connect the button from the UI file
    connect(ui->actionButton, &QPushButton::clicked, this, &AutoPatcher::checkForUpdates);
    connect(ui->btnClose, &QPushButton::clicked, this, &QWidget::close);
}

AutoPatcher::~AutoPatcher()
{
    delete ui;
}

void AutoPatcher::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void AutoPatcher::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        move(event->globalPosition().toPoint() - m_dragPosition);
        event->accept();
    }
}

void AutoPatcher::checkForUpdates()
{
    ui->statusLabel->setText("Checking version...");
    ui->actionButton->setEnabled(false);

    QNetworkRequest request(QUrl("https://www.dropbox.com/scl/fi/h5reo3zbr1uca6z86d6cc/version.json?rlkey=1xugq8fialwrrh493ck7vwm8d&st=crsfvutb&dl=1")); // Ensure QUrl is used

    // REQUIRED for modern web servers
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    // OPTIONAL: Some servers block requests without a User-Agent (like GitHub)
    request.setRawHeader("User-Agent", "AutoPatcherClient/1.0");

    reply = manager->get(request);

    // Connect SSL errors specifically to debug them
    connect(reply, &QNetworkReply::sslErrors, this, [](const QList<QSslError> &errors){
        for(const auto &error : errors) {
            qDebug() << "SSL Error:" << error.errorString();
        }
    });

    connect(reply, &QNetworkReply::finished, this, &AutoPatcher::onVersionCheckFinished);
}

QString AutoPatcher::getCurrentVersion()
{
    QFile versionFile(versionFilePath);

    // Check if file exists
    if (!versionFile.open(QIODevice::ReadOnly)) return "0.0.0";

    QByteArray data = versionFile.readAll();

    currentLocalVersion = QString(data);
    return QString(data);
}


void AutoPatcher::onVersionCheckFinished()
{
    QString version = getCurrentVersion();

    if (version == "0.0.0")
    {
        qDebug() << "Couldn't find: " << versionFilePath;
        ui->statusLabel->setText("Couldn't find: " + versionFilePath);
        return;
    }

    // Check for Network Layer Errors (DNS, Connection Refused, SSL)
    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << "Network Error:" << reply->errorString();
        qDebug() << "Error Code:" << reply->error();

        ui->statusLabel->setText("Net Error: " + reply->errorString());
        ui->actionButton->setEnabled(true);
        reply->deleteLater();
        return;
    }

    // Check HTTP Status Code (Did the server actually say OK?)
    QVariant statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    int httpCode = statusCode.toInt();

    if (httpCode != 200) {
        qDebug() << "Server Error. HTTP Code:" << httpCode;

        // Check if it's a redirect that wasn't followed
        QVariant redirectUrl = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        if (!redirectUrl.toUrl().isEmpty()) {
            qDebug() << "Redirect detected to:" << redirectUrl.toUrl();
        }

        ui->statusLabel->setText("Server Error: HTTP " + QString::number(httpCode));
        ui->actionButton->setEnabled(true);
        reply->deleteLater();
        return;
    }

    // Success - Parse Data
    QByteArray response = reply->readAll();

    qDebug() << "==========================================";
    qDebug() << "SERVER RESPONSE:" << response;
    qDebug() << "==========================================";

    QJsonDocument jsonDoc = QJsonDocument::fromJson(response);

    // Check if JSON is valid
    if (jsonDoc.isNull()) {
        qDebug() << "JSON PARSING ERROR: The response is not valid JSON.";
        ui->statusLabel->setText("Error: Server returned invalid data (HTML?).");
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();

    QString remoteVersion = jsonObj["version"].toString();
    downloadUrl = jsonObj["url"].toString();

    if (remoteVersion.isEmpty() || downloadUrl.isEmpty()) {
        ui->statusLabel->setText("Invalid server response.");
        ui->actionButton->setEnabled(true);
        return;
    }

    if (remoteVersion != currentLocalVersion) {
        ui->statusLabel->setText("Found v" + remoteVersion + ". Downloading...");

        QNetworkRequest request(downloadUrl);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

        reply = manager->get(request);
        connect(reply, &QNetworkReply::downloadProgress, this, &AutoPatcher::onDownloadProgress);
        connect(reply, &QNetworkReply::finished, this, &AutoPatcher::onDownloadFinished);
    } else {
        ui->statusLabel->setText("Already up to date.");
        ui->actionButton->setEnabled(true);
    }
}


void AutoPatcher::onDownloadProgress(qint64 bytesRead, qint64 totalBytes)
{
    ui->progressBar->setMaximum(totalBytes);
    ui->progressBar->setValue(bytesRead);
}

void AutoPatcher::onDownloadFinished()
{
    if (reply->error() != QNetworkReply::NoError) {
        ui->statusLabel->setText("Download Error.");
        ui->actionButton->setEnabled(true);
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    // Save temporary zip
    QString tempPath = QCoreApplication::applicationDirPath() + "/update.zip";
    QFile file(tempPath);
    if (!file.open(QIODevice::WriteOnly)) {
        ui->statusLabel->setText("File Access Error.");
        ui->actionButton->setEnabled(true);
        return;
    }
    file.write(data);
    file.close();

    ui->statusLabel->setText("Extracting update...");

    // Define where to extract
    QString installPath = QCoreApplication::applicationDirPath();

    // This now calls the miniz C code
    if (UnzipHelper::extract(tempPath, installPath)) {
        ui->statusLabel->setText("Update installed! Please restart.");
        QFile::remove(tempPath);
    } else {
        ui->statusLabel->setText("Extraction failed (Archive Error).");
        QFile::remove(tempPath);
    }
    ui->actionButton->setEnabled(true);
}
