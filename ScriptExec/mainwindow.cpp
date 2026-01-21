#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "paintwidget.h"
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QUdpSocket>
#include <QTimer>

static PaintWidget *gPaint = nullptr; //указатель на виджет рисования фигур

//регистрация функций в QScriptEngine для их последующего вызова из скрипта
static QScriptValue jsClear(QScriptContext *, QScriptEngine *)
{
    gPaint->clear();
    return QScriptValue();
}

static QScriptValue jsDrawFilledCircle(QScriptContext *c, QScriptEngine *)
{
    gPaint->drawFilledCircle(
        c->argument(0).toInt32(),
        c->argument(1).toInt32(),
        c->argument(2).toInt32()
        );
    return QScriptValue();
}

static QScriptValue jsDrawCircle(QScriptContext *c, QScriptEngine *)
{
    gPaint->drawCircle(
        c->argument(0).toInt32(),
        c->argument(1).toInt32(),
        c->argument(2).toInt32()
        );
    return QScriptValue();
}

static QScriptValue jsDrawTriangle(QScriptContext *c, QScriptEngine *)
{
    gPaint->drawTriangle(
        c->argument(0).toInt32(), c->argument(1).toInt32(),
        c->argument(2).toInt32(), c->argument(3).toInt32(),
        QColor(c->argument(4).toString()),
        QColor(c->argument(5).toString())
        );
    return QScriptValue();
}

static QScriptValue jsDrawRect(QScriptContext *c, QScriptEngine *)
{
    gPaint->drawRect(
        c->argument(0).toInt32(),
        c->argument(1).toInt32(),
        c->argument(2).toInt32(),
        c->argument(3).toInt32(),
        QColor(c->argument(4).toString()),
        QColor(c->argument(5).toString())
        );
    return QScriptValue();
}

static QScriptValue jsDrawLine(QScriptContext *c, QScriptEngine *)
{
    gPaint->drawLine(
        c->argument(0).toInt32(),
        c->argument(1).toInt32(),
        c->argument(2).toInt32(),
        c->argument(3).toInt32(),
        QColor(c->argument(4).toString())
        );
    return QScriptValue();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    socket = new QUdpSocket(this);
    socket->bind(static_cast<quint16>(0)); //привязка к любому локальному порту
    connect(socket, &QUdpSocket::readyRead, this, &MainWindow::onResponse); //вызов функции обработки пакетов при их поступлении
    serverFound = false;

    discoverTimer = new QTimer(this);
    connect(discoverTimer, &QTimer::timeout, this, &MainWindow::sendDiscover); //таймер для вызова функции для попытки установления соединения с сервером
    discoverTimer->start(1000);

    paint  = new PaintWidget(ui->paintWidget);
    gPaint = paint;
    ui->verticalLayout->addWidget(paint);

    registerFunctions();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::sendDiscover() {
    if(serverFound) { //если соединение с сервером установлено, прекращаются попытки с ним связаться
        discoverTimer->stop();
    }
    else { //установка соединения с сервером
        QString ipStr = ui->ipLineEdit->text();
        QString portStr = ui->portLineEdit->text();
        if(ipStr == "...") { //если строка для ручного ввода ip адреса пуста
            socket->writeDatagram("DISCOVER", QHostAddress::Broadcast, 45454); //установка broadcast режима для соединения с доступным сервером
        }
        else {
            if(portStr == "" || portStr.toInt() < 1024 || portStr.toInt() > 49151) { //проверка корректности ручного ввода номера сокета
                QMessageBox::warning(this, "Ошибка", "Порт должен находится в диапазоне от 1024 до 49151");
                ui->portLineEdit->clear();
                serverFound = true; //в случае ошибки ввода номера сокета, проверка правильности ввода прекратиться, во избежание бесконечной рекурсии
                return;
            }
            QStringList ipSplit = ipStr.split('.');
            for (int i = 0; i < 4; i++) {
                if(ipSplit[i].toInt() < 0 || ipSplit[i].toInt() > 255 || ipSplit[i] == "") { //проверка корректности ручного ввода ip
                    QMessageBox::warning(this, "Ошибка", "IP адрес введён некорректно");
                    serverFound = true; //в случае ошибки ввода ip, проверка правильности ввода прекратиться, во избежание бесконечной рекурсии
                    return;
                }
            }
            QHostAddress ip(ipStr);
            socket->writeDatagram("DISCOVER", ip, static_cast<quint16>(portStr.toInt())); //установка соединения с сервером
        }
    }
}

void MainWindow::registerFunctions() //регистрация функций в движке
{
    engine.globalObject().setProperty("clear", engine.newFunction(jsClear));
    engine.globalObject().setProperty("drawFilledCircle", engine.newFunction(jsDrawFilledCircle));
    engine.globalObject().setProperty("drawCircle", engine.newFunction(jsDrawCircle));
    engine.globalObject().setProperty("drawTriangle", engine.newFunction(jsDrawTriangle));
    engine.globalObject().setProperty("drawRect", engine.newFunction(jsDrawRect));
    engine.globalObject().setProperty("drawLine", engine.newFunction(jsDrawLine));
}

void MainWindow::on_runButton_clicked()
{
    engine.evaluate(script);
}

void MainWindow::on_loadButton_clicked() //открытие окна для загрузки скрипта
{
    QString name = QFileDialog::getOpenFileName(this, "Открыть", "", "*.qs");
    if(name.isEmpty()){
        return;
    }

    QFile file(name);
    if (file.open(QIODevice::ReadOnly)) {
        QTextStream in(&file);
        script = in.readAll(); //в переменную помещается загруженный скрипт
        file.close();
        QMessageBox::information(this,"Успех", "Скрипт загружен и готов к запуску");
        ui->runButton->setEnabled(1);
    }
}

void MainWindow::on_requestButton_clicked() //функция отправки запроса на получение скрипта
{
    if(!serverFound) { //если нет соединения с сервером, запуститься функция для его установления
        QMessageBox::warning(this, "Ошибка", "Сервер не найден");
        discoverTimer->start(1000);
        ui->runButton->setEnabled(0);
        return;
    }
    else {
        serverFound = false; //если соединение с сервером установлено, попытки его установить прекратяться
        ui->runButton->setEnabled(1);
    }
    QByteArray request = "GET_DATA";
    socket->writeDatagram(request, serverAddress, serverPort); //отправка запроса на получение скрипта
}

void MainWindow::onResponse() { //функция обработки входяших пакетов
    while(socket->hasPendingDatagrams()) {
        QByteArray data;
        data.resize(socket->pendingDatagramSize());

        QHostAddress sender;
        quint16 senderPort;

        socket->readDatagram(data.data(), data.size(), &sender, &senderPort);
        QString msg = QString::fromUtf8(data).trimmed();

        if(msg.startsWith("SERVER_HERE")) { //первичное сообщение от сервера об установлении соединения
            serverAddress = sender; //переменым ip и сокета присваиваются соответствующие значения, полученные от сервера
            serverPort = senderPort;
            serverFound = true; //прекращаются попытки установить соединение с сервером
        }
        else if(msg.startsWith("SCRIPT_BEGIN")){ //получен скрипт
            script = msg.mid(QString("SCRIPT_BEGIN").length()); //убирается идентификатор скрипта
            ui->runButton->setEnabled(1);
            QMessageBox::information(this, "Успех", "Скрипт получен и готов к запуску");
            serverFound = true; //прекращаются попытки установить соединение с сервером
        }
        else { //если в пакете не скрипт
            serverFound = false;
            QMessageBox::warning(this, "Ошибка", "Сервер не найден или получен некорректный скрипт");
            discoverTimer->start(1000);
            ui->runButton->setEnabled(0);
        }
    }
}

void MainWindow::on_applyButton_clicked() //кнопка установления соединения с сервером по введённым вручную ip и сокету
{
    serverFound = false;
    sendDiscover();
}
