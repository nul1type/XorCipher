#ifndef XORCIPHER_H
#define XORCIPHER_H

#include <QObject>
#include <QDir>
#include <QTimer>
#include <QAtomicInt>

class XorCipher : public QObject
{
    Q_OBJECT
public:
    explicit XorCipher(QObject *parent = nullptr);
    ~XorCipher() = default;
    void setInputFolder(const QString &name);
    void setOutputFolder(const QString &name);
    void setFileMask(const QString &mask);
    void setXorMask(const QByteArray &mask);
    void rewriteMode(bool mode);
    void inputDeleteMode(bool mode);

public slots:
    void singleRun();
    void runWithTimer(int time);
    void stop();

signals:
    void progressChanged(int percent);
    void finished(const QString &msg);
    void stopped();

private:
    QString generateOutputFileName(const QFileInfo &fileInfo, const QDir &outDir);
    QString inputFolder;
    QString outputFolder;
    QString fileMask;
    QByteArray xorMask;
    int time;
    bool rewrite;
    bool inputDelete;
    QAtomicInt stopFlag;
    QAtomicInt isRunning;
    QTimer *timer;
};

#endif // XORCIPHER_H
