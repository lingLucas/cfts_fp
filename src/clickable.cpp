#include "clickable.h"

#include <QMouseEvent>

Clickable::Clickable(QWidget *parent)
    : QLabel(parent)
{
    setMouseTracking(true);

    playBtn = new QPushButton(this);
    playBtn->setIcon(QIcon(":/icons/start.png"));
    playBtn->setIconSize(QSize(60, 60));
    playBtn->setFixedSize(60, 60);
    playBtn->setFlat(true);
    playBtn->setCursor(Qt::PointingHandCursor);
    playBtn->hide();

    connect(playBtn, &QPushButton::clicked, this, [this]() {
        emit playClicked(m_index);
    });
}

void Clickable::setIndex(int idx)
{
    m_index = idx;
}

int Clickable::index() const
{
    return m_index;
}

void Clickable::enterEvent(QEnterEvent *event)
{
    playBtn->show();
    QLabel::enterEvent(event);
}

void Clickable::leaveEvent(QEvent *event)
{
    playBtn->hide();
    QLabel::leaveEvent(event);
}


void Clickable::resizeEvent(QResizeEvent *)
{
    centerPlayButton();
}

void Clickable::centerPlayButton()
{
    int x = (width() - playBtn->width()) / 2;
    int y = (height() - playBtn->height()) / 2;
    playBtn->move(x, y);
}

void Clickable::setBtnState(BtnState state)
{
    if (m_state == state)
        return;

    m_state = state;

    if (m_state == BtnState::Play) {
        playBtn->setIcon(QIcon(":/icons/start.png"));
    } else {
        playBtn->setIcon(QIcon(":/icons/stop.png"));
    }
}
