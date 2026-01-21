#include "paintwidget.h"

PaintWidget::PaintWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(740, 440);
    setStyleSheet("background:white;");
}

void PaintWidget::clear()
{
    commands.clear();
    update();
}

void PaintWidget::drawFilledCircle(int x, int y, int r)
{
    commands.append([=](QPainter &p){
        p.setBrush(Qt::blue);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPoint(x,y), r, r);
    });
    update();
}

void PaintWidget::drawCircle(int x, int y, int r)
{
    commands.append([=](QPainter &p){
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(64,224,208), 3)); // бирюзовый
        p.drawEllipse(QPoint(x,y), r, r);
    });
    update();
}

void PaintWidget::drawTriangle(int x,int y,int w,int h, QColor borderColor, QColor fillColor)
{
    commands.append([=](QPainter &p){
        p.setBrush(QBrush(fillColor));
        p.setPen(QPen(borderColor));
        QPolygon poly;
        poly << QPoint(x + w/2, y) << QPoint(x, y + h) << QPoint(x + w, y + h);
        p.drawPolygon(poly);
    });
    update();
}

void PaintWidget::drawRect(int x, int y, int w, int h, QColor borderColor, QColor fillColor)
{
    commands.append([=](QPainter &p){
        p.setBrush(QBrush(fillColor));
        p.setPen(QPen(borderColor));
        p.drawRect(x,y,w,h);
    });
    update();
}

void PaintWidget::drawLine(int x1, int y1, int x2, int y2, QColor color)
{
    commands.append([=](QPainter &p){
        p.setPen(QPen(color, 2));
        p.drawLine(x1,y1,x2,y2);
    });
    update();
}

void PaintWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    for (auto &cmd : commands)
        cmd(painter);
}
