#ifndef PAINTWIDGET_H
#define PAINTWIDGET_H

#include <QWidget>
#include <QPainter>
#include <functional>

class PaintWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PaintWidget(QWidget *parent = nullptr);

    void clear();
    void drawFilledCircle(int x, int y, int r);
    void drawCircle(int x, int y, int r);
    void drawTriangle(int x, int y, int w, int h, QColor color, QColor fillColor);
    void drawRect(int x, int y, int w, int h, QColor color, QColor fillColor);
    void drawLine(int x1, int y1, int x2, int y2, QColor color);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QList<std::function<void(QPainter&)>> commands;

};
#endif // PAINTWIDGET_H
