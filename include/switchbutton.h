#ifndef SWITCHBUTTON_H
#define SWITCHBUTTON_H

#include <QWidget>
#include <QPropertyAnimation>

class SwitchButton : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int offset READ offset WRITE setOffset)
public:
    explicit SwitchButton(QWidget *parent = nullptr);
    QSize sizeHint() const override;

    bool isChecked() const { return m_checked; }
    void setChecked(bool checked);

signals:
    void toggled(bool checked);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    int offset() const { return m_offset; }
    void setOffset(int value);

private:
    bool m_checked = false;
    int m_offset = 0;

    QPropertyAnimation *m_anim;

};

#endif // SWITCHBUTTON_H
