#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScriptEngine>
#include <QString>
#include <QUdpSocket>
#include <QTimer>
#include "paintwidget.h"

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
    void onResponse();

    void on_loadButton_clicked();
    void on_runButton_clicked();
    void on_requestButton_clicked();
    void on_applyButton_clicked();

private:
    Ui::MainWindow *ui;
    QUdpSocket *socket;
    QHostAddress serverAddress;
    quint16 serverPort;
    QString script;
    PaintWidget *paint;
    QScriptEngine engine;
    QTimer *discoverTimer;

    bool scriptReceived;
    bool serverFound;
    void registerFunctions();
    void sendDiscover();
};
#endif // MAINWINDOW_H
