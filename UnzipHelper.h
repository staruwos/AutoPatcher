#ifndef UNZIPHELPER_H
#define UNZIPHELPER_H

#include <QString>
#include <QDir>
#include <QDebug>
#include "miniz.h"

class UnzipHelper {
public:
    static bool extract(const QString &zipPath, const QString &destDir) {

        // Initialize the miniz zip reader
        mz_zip_archive zip_archive;
        memset(&zip_archive, 0, sizeof(zip_archive));

        // Convert QString to local C-string
        QByteArray zipPathBytes = zipPath.toLocal8Bit();

        if (!mz_zip_reader_init_file(&zip_archive, zipPathBytes.constData(), 0)) {
            qDebug() << "Failed to open zip file.";
            return false;
        }

        int fileCount = (int)mz_zip_reader_get_num_files(&zip_archive);
        bool success = true;

        // Loop through files
        for (int i = 0; i < fileCount; i++) {
            mz_zip_archive_file_stat file_stat;
            if (!mz_zip_reader_file_stat(&zip_archive, i, &file_stat)) {
                continue;
            }

            QString fileName = QString::fromLocal8Bit(file_stat.m_filename);
            QString fullPath = destDir + QDir::separator() + fileName;

            // Handle Directories
            if (mz_zip_reader_is_file_a_directory(&zip_archive, i)) {
                QDir dir(fullPath);
                if (!dir.exists()) dir.mkpath(".");
                continue;
            }

            // Create Parent Directory if needed (for files in subfolders)
            QFileInfo fileInfo(fullPath);
            QDir parentDir = fileInfo.dir();
            if (!parentDir.exists()) {
                parentDir.mkpath(".");
            }

            // Extract File
            // We extract directly to disk
            QByteArray fullPathBytes = fullPath.toLocal8Bit();
            if (!mz_zip_reader_extract_to_file(&zip_archive, i, fullPathBytes.constData(), 0)) {
                qDebug() << "Failed to extract file:" << fileName;
                success = false;
                break;
            }
        }

        // Cleanup
        mz_zip_reader_end(&zip_archive);
        return success;
    }
};

#endif // UNZIPHELPER_H
