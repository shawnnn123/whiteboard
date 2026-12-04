#include "awaybar.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

AwayBar::AwayBar(QWidget *parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
{
    setObjectName(QStringLiteral("awayBar"));
    // 关闭这个浮动小窗不应该导致整个程序退出
    setAttribute(Qt::WA_QuitOnClose, false);
    setFixedSize(540, 132);

    setStyleSheet(QStringLiteral(
        "QWidget#awayBar { background:rgba(28,28,30,0.92); border-radius:16px; }"
        "QLabel { color:#fff; font-size:22px; font-weight:600; }"
        "QPushButton { border:0; border-radius:10px; background:#007AFF; color:#fff;"
        "  font-size:19px; font-weight:600; padding:10px 14px; }"
        "QPushButton#backPlain { background:rgba(255,255,255,0.16); color:#fff; }"
    ));

    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(18, 14, 18, 14);
    lay->setSpacing(10);

    QLabel *label = new QLabel(QStringLiteral("暂离中 · 可操作电脑更换画面"), this);
    label->setAlignment(Qt::AlignCenter);

    QHBoxLayout *row = new QHBoxLayout();
    row->setSpacing(8);
    QPushButton *backPlain = new QPushButton(QStringLiteral("直接返回"), this);
    backPlain->setObjectName(QStringLiteral("backPlain"));
    QPushButton *backShot = new QPushButton(QStringLiteral("更换截图并返回"), this);

    row->addWidget(backPlain);
    row->addWidget(backShot);
    lay->addWidget(label);
    lay->addLayout(row);

    connect(backPlain, &QPushButton::clicked, this,
            [this]() { emit returnRequested(false); });
    connect(backShot, &QPushButton::clicked, this,
            [this]() { emit returnRequested(true); });

    hide();
}
