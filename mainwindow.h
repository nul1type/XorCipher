#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "XorCipher.h"
#include <QFileDialog>
#include <QDir>
#include <QThread>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_pushButton_clicked();

    void on_pushButton_2_clicked();

    void on_pushButton_3_clicked();

    void handleModificatorFinished(const QString& msg);

    void handleModificatorStopped();

private:
    Ui::MainWindow *ui;
    XorCipher* xorCipher;
    QThread xorThread;
    bool runStatus = false;
};
#endif // MAINWINDOW_H
