#pragma once

#include <QColor>
#include <QWidget>

// LED 状态灯：一个带径向渐变光晕的圆，on 亮色 / off 暗灰。
class LedWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool on READ isOn WRITE setOn)
    Q_PROPERTY(QColor color READ color WRITE setColor)
public:
    explicit LedWidget(QWidget* parent = nullptr);

    bool isOn() const { return on_; }
    QColor color() const { return color_; }

public slots:
    void setOn(bool on);
    void setColor(const QColor& c);

protected:
    void paintEvent(QPaintEvent* e) override;

private:
    bool on_ = false;
    QColor color_ = Qt::green;
};
