#include "mainwindow.h"
#include "./ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    xorCipher = new XorCipher();
    xorCipher->moveToThread(&xorThread);
    connect(&xorThread, &QThread::finished, xorCipher, &QObject::deleteLater);
    connect(xorCipher, &XorCipher::progressChanged, ui->progressBar,&QProgressBar::setValue);
    connect(xorCipher, &XorCipher::finished, this, &MainWindow::handleModificatorFinished);
    connect(xorCipher, &XorCipher::stopped, this, &MainWindow::handleModificatorStopped);
    xorThread.start();
    ui->progressBar->setRange(0,100);
    ui->progressBar->reset();
    ui->radioButton_2->setChecked(true);
    ui->radioButton_4->setChecked(true);
}

MainWindow::~MainWindow()
{
    xorThread.quit();
    xorThread.wait();
    delete ui;
}

void MainWindow::on_pushButton_clicked()
{
    QString folderPath = QFileDialog::getExistingDirectory(this,"Выберите папку с файлами",QDir::homePath(),QFileDialog::ShowDirsOnly);
    if(!folderPath.isEmpty()) {
        statusBar()->showMessage("Выбрана папка: " + folderPath, 3000);
        xorCipher->setInputFolder(folderPath);
    }
    else {
        statusBar()->showMessage("Выбор отменён", 2000);
    }
}


void MainWindow::on_pushButton_2_clicked()
{
    QString folderPath = QFileDialog::getExistingDirectory(this,"Выберите папку для вывода",QDir::homePath(),QFileDialog::ShowDirsOnly);
    if(!folderPath.isEmpty()) {
        statusBar()->showMessage("Выбрана папка: " + folderPath, 3000);
        xorCipher->setOutputFolder(folderPath);
    }
    else {
        statusBar()->showMessage("Выбор отменён", 2000);
    }
}


void MainWindow::on_pushButton_3_clicked()
{
    if(runStatus) {
        QMetaObject::invokeMethod(xorCipher, "stop", Qt::QueuedConnection);
        statusBar()->showMessage("Остановка", 3000);
        return;
    }
    QString fileMask = ui->lineEdit->text();
    xorCipher->setFileMask(fileMask);
    bool rewrite = ui->radioButton->isChecked();
    xorCipher->rewriteMode(rewrite);
    bool inputDelete = ui->checkBox->isChecked();
    xorCipher->inputDeleteMode(inputDelete);
    QString hexText = ui->lineEdit_2->text();
    QByteArray byteArray = QByteArray::fromHex(hexText.toLatin1());
    xorCipher->setXorMask(byteArray);
    if(ui->radioButton->isChecked()) {
        xorCipher->rewriteMode(true);
    }
    if(ui->radioButton_3->isChecked()) {
        QTime time = ui->timeEdit->time();
        QMetaObject::invokeMethod(xorCipher, "runWithTimer", Qt::QueuedConnection, Q_ARG(int, QTime(0,0).secsTo(time)*1000/60));
    }
    else {
        QMetaObject::invokeMethod(xorCipher, "singleRun", Qt::QueuedConnection);
    }
    statusBar()->showMessage("Запущено", 3000);
    runStatus = true;
    ui->pushButton_3->setText("Остановить");
}

void MainWindow::handleModificatorFinished(const QString& msg) {
    statusBar()->showMessage(msg, 3000);
}

void MainWindow::handleModificatorStopped()
{
    ui->pushButton_3->setText("Начать обработку");
    runStatus = false;
    statusBar()->showMessage("Завершено", 3000);
}
