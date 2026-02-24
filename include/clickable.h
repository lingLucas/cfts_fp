#ifndef CLICKABLE_H
#define CLICKABLE_H

#include <QLabel>
#include <QPushButton>


class Clickable: public QLabel
{
    Q_OBJECT
public:
    explicit Clickable(QWidget *parent = nullptr);

    enum class BtnState {
        Play,
        Stop
    };

    void setIndex(int idx);
    int index() const;

    void setBtnState(BtnState state);

signals:
    void playClicked(int index);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QPushButton *playBtn;
    void centerPlayButton();
    int m_index = -1;

    BtnState m_state = BtnState::Play;
};

#endif // CLICKABLE_H
