#include "switchbutton.h"
#include <QPainter>
#include <QMouseEvent>

SwitchButton::SwitchButton(QWidget *parent)
    : QWidget{parent}
{
    setFixedSize(50, 26);

    m_anim = new QPropertyAnimation(this, "offset", this);
    m_anim->setDuration(150);
}


QSize SwitchButton::sizeHint() const
{
    return QSize(50, 26);
}

void SwitchButton::setChecked(bool checked)
{
    if (m_checked == checked)
        return;

    m_checked = checked;

    m_anim->stop();
    m_anim->setStartValue(m_offset);
    m_anim->setEndValue(checked ? width() - height() : 0);
    m_anim->start();

    emit toggled(m_checked);
    update();
}

void SwitchButton::mousePressEvent(QMouseEvent *)
{
    setChecked(!m_checked);
}

void SwitchButton::setOffset(int value)
{
    m_offset = value;
    update();
}

void SwitchButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRect bgRect(0, 0, width(), height());

    QColor bgColor = m_checked ? QColor(0, 170, 0) : QColor(180, 180, 180);
    p.setBrush(bgColor);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(bgRect, height() / 2, height() / 2);

    QRect knobRect(m_offset, 0, height(), height());
    p.setBrush(Qt::white);
    p.drawEllipse(knobRect.adjusted(2, 2, -2, -2));
}
