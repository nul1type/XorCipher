#include "XorCipher.h"
#include <QFile>
#include <QFileInfo>

XorCipher::XorCipher(QObject *parent)
    : QObject(parent)
    , inputFolder("")
    , outputFolder("")
    , fileMask("")
    , time(0)
    , rewrite(false)
    , inputDelete(false)
    , stopFlag(0)
    , timer(nullptr)
    , isRunning(0)
{
}

void XorCipher::setInputFolder(const QString &name)
{
    inputFolder = name;
}

void XorCipher::setOutputFolder(const QString &name)
{
    outputFolder = name;
}

void XorCipher::setFileMask(const QString &mask)
{
    fileMask = mask;
}

void XorCipher::setXorMask(const QByteArray &mask)
{
    xorMask = mask;
}

void XorCipher::rewriteMode(bool mode)
{
    rewrite = mode;
}

void XorCipher::inputDeleteMode(bool mode) {
    inputDelete = mode;
}

void XorCipher::stop()
{
    stopFlag = 1;
    if (timer && timer->isActive()) {
        timer->stop();
        if (!isRunning.loadAcquire()) {
            emit stopped();
        }
    } else if (!isRunning.loadAcquire()) {
        emit stopped();
    }
}

void XorCipher::runWithTimer(int time)
{
    if (time <= 0) {
        singleRun();
        return;
    }
    this->time = time;
    stopFlag = 0;
    if (!timer) {
        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &XorCipher::singleRun);
    }
    if (timer->isActive())
        timer->stop();

    timer->start(time);
}

void XorCipher::singleRun()
{
    if (isRunning.loadAcquire())
        return;
    stopFlag = 0;
    isRunning.storeRelease(1);
    bool timerWasActive = (timer && timer->isActive());
    if (inputFolder.isEmpty() || outputFolder.isEmpty()) {
        emit finished("Не выбран путь");
        if (!timerWasActive) {
            emit stopped();
        }
        isRunning.storeRelease(0);
        return;
    }
    QDir inDir(inputFolder);
    if (!inDir.exists()) {
        emit finished("Входная директория не найдена");
        if (!timerWasActive) {
            emit stopped();
        }
        isRunning.storeRelease(0);
        return;
    }
    QDir outDir(outputFolder);
    if (!outDir.exists()) {
        emit finished("Выходная директория не найдена");
        if (!timerWasActive) {
            emit stopped();
        }
        isRunning.storeRelease(0);
        return;
    }
    if (xorMask.size() != 8) {
        emit finished("Маска XOR должна быть ровно 8 байт");
        if (!timerWasActive) {
            emit stopped();
        }
        isRunning.storeRelease(0);
        return;
    }
    QStringList filters;
    filters << fileMask;
    inDir.setNameFilters(filters);
    inDir.setFilter(QDir::Files | QDir::Readable);
    QFileInfoList fileList = inDir.entryInfoList();
    int total = fileList.size();
    if (total == 0) {
        emit finished("Нет файлов по маске");
        if (!timerWasActive) {
            emit stopped();
        }
        isRunning.storeRelease(0);
        return;
    }
    int processed = 0;
    foreach (const QFileInfo &inFi, fileList) {
        if (stopFlag.loadAcquire()) {
            emit stopped();
            isRunning.storeRelease(0);
            return;
        }
        QString inFilePath = inFi.absoluteFilePath();
        QString outFileName = generateOutputFileName(inFi, outDir);
        QString outFilePath = outDir.absoluteFilePath(outFileName);
        QFile inFile(inFilePath);
        if (!inFile.open(QIODevice::ReadOnly)) {
            stop();
            emit finished("Не удалось открыть файл: " + inFilePath);
            isRunning.storeRelease(0);
            return;
        }
        QFile outFile(outFilePath);
        if (!outFile.open(QIODevice::WriteOnly)) {
            inFile.close();
            stop();
            emit finished("Не удалось создать файл: " + outFilePath);
            isRunning.storeRelease(0);
            return;
        }
        const qint64 bufSize = 4096;
        QByteArray buffer;
        buffer.resize(bufSize);
        qint64 bytesRead;
        qint64 pos = 0;
        while ((bytesRead = inFile.read(buffer.data(), bufSize)) > 0) {
            if (stopFlag.loadAcquire()) {
                inFile.close();
                outFile.close();
                outFile.remove();
                emit stopped();
                isRunning.storeRelease(0);
                return;
            }
            for (int i = 0; i < bytesRead; ++i) {
                int maskIndex = (pos + i) % 8;
                buffer[i] = buffer[i] ^ xorMask[maskIndex];
            }
            outFile.write(buffer.constData(), bytesRead);
            pos += bytesRead;
        }
        inFile.close();
        if (inputDelete) {
            inFile.remove();
        }
        outFile.close();
        ++processed;
        emit progressChanged(processed * 100 / total);
    }
    emit finished("Обработка завершена");
    if (!timerWasActive) {
        emit stopped();
    }
    isRunning.storeRelease(0);
}

QString XorCipher::generateOutputFileName(const QFileInfo &fileInfo, const QDir &outDir)
{
    QString baseName = fileInfo.completeBaseName();
    QString suffix = fileInfo.suffix();
    QString fileName = fileInfo.fileName();
    if (rewrite) {
        return fileName;
    }
    QString candidate = fileName;
    int counter = 1;
    while (outDir.exists(candidate)) {
        if (suffix.isEmpty()) {
            candidate = baseName + QString::number(counter);
        }
        else {
            candidate = baseName + QString::number(counter) + "." + suffix;
        }
        ++counter;
    }
    return candidate;
}
