#include "penpanel.h"
#include "iconset.h"
#include "svgicons.h"

#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QHBoxLayout>
#include <QStyle>
#include <QVariant>

PenPanel::PenPanel(QWidget *parent)
    : SidePanel(QStringLiteral("penPanel"), parent, ChromeMetal)
{
    QLabel *title = new QLabel(QStringLiteral("画笔设置"), this);
    title->setObjectName(QStringLiteral("title"));
    contentLayout()->addWidget(title);

    // ---------- 1. 画布背景 ----------
    QLabel *bgLabel = new QLabel(QStringLiteral("画布背景"), this);
    bgLabel->setObjectName(QStringLiteral("sub"));
    contentLayout()->addWidget(bgLabel);

    QHBoxLayout *bgRow = new QHBoxLayout();
    bgRow->setSpacing(8);

    // 第 0 项是“截屏背景”，用显示器图标；其余 4 项直接用色块表示。
    struct BgDef { const char *tip; QColor color; bool image; };
    const BgDef bgDefs[5] = {
        { "截屏背景", QColor("#007AFF"), true },
        { "黑色",     QColor("#1c1c1e"), false },
        { "白色",     QColor("#ffffff"), false },
        { "蓝色",     QColor("#0A84FF"), false },
        { "绿色",     QColor("#34C759"), false }
    };
    for (int i = 0; i < 5; ++i) {
        QPushButton *button = new QPushButton(this);
        button->setObjectName(QStringLiteral("bgBtn"));
        button->setFixedSize(56, 56);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(QString::fromUtf8(bgDefs[i].tip));

        QIcon normal = bgDefs[i].image
            ? Icons::strokeIcon(IconPath::COMPUTER, QColor("#1c1c1e"), QSize(36, 36), 2.1)
            : Icons::solidSquare(bgDefs[i].color, QColor(), QSize(38, 38));
        QIcon active = bgDefs[i].image
            ? Icons::strokeIcon(IconPath::COMPUTER, QColor("#007AFF"), QSize(36, 36), 2.2)
            : Icons::solidSquare(bgDefs[i].color, QColor("#007AFF"), QSize(38, 38));
        button->setIcon(normal);
        button->setIconSize(QSize(38, 38));

        m_bgIcons.append(IconPair{ normal, active });
        m_bgButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, i]() {
            emit backgroundSelected(i);
        });
        bgRow->addWidget(button);
    }
    setSelectedBackground(0);
    bgRow->addStretch(1);
    contentLayout()->addLayout(bgRow);

    // ---------- 2. 笔迹颜色 ----------
    QLabel *colorLabel = new QLabel(QStringLiteral("笔迹颜色"), this);
    colorLabel->setObjectName(QStringLiteral("sub"));
    contentLayout()->addWidget(colorLabel);

    QHBoxLayout *colorRow = new QHBoxLayout();
    colorRow->setSpacing(8);
    const QVector<QColor> colors = {
        QColor("#FF3B30"), QColor("#007AFF"), QColor("#FFCC00"),
        QColor("#34C759"), QColor("#FFFFFF")
    };
    const char *colorTips[5] = { "红", "蓝", "黄", "绿", "白" };
    for (int i = 0; i < colors.size(); ++i) {
        QPushButton *button = new QPushButton(this);
        button->setObjectName(QStringLiteral("colorBtn"));
        button->setFixedSize(56, 56);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(QString::fromUtf8(colorTips[i]));

        QIcon normal = Icons::filledCircle(colors.at(i), QColor(), QSize(38, 38));
        QIcon active = Icons::filledCircle(colors.at(i), QColor("#007AFF"), QSize(38, 38));
        button->setIcon(normal);
        button->setIconSize(QSize(38, 38));
        m_colorIcons.append(IconPair{ normal, active });
        m_colorButtons.append(button);

        // 直接把 QColor 值发出去，主窗口不需要知道是第几个按钮
        connect(button, &QPushButton::clicked, this, [this, i, color = colors.at(i)]() {
            selectOne(m_colorButtons, m_colorIcons, i);
            emit colorSelected(color);
        });
        colorRow->addWidget(button);
    }
    selectOne(m_colorButtons, m_colorIcons, 1); // 默认蓝色
    colorRow->addStretch(1);
    contentLayout()->addLayout(colorRow);

    // ---------- 3. 笔画粗细 ----------
    QLabel *sizeLabel = new QLabel(QStringLiteral("笔画粗细"), this);
    sizeLabel->setObjectName(QStringLiteral("sub"));
    contentLayout()->addWidget(sizeLabel);

    QHBoxLayout *sizeRow = new QHBoxLayout();
    sizeRow->setSpacing(8);
    const QVector<int> sizes = { 2, 4, 7, 12, 18 };
    const double strokeWidths[5] = { 1.0, 2.5, 4.5, 7.0, 10.0 };
    const char *sizeTips[5] = { "极细", "细", "中", "粗", "极粗" };
    for (int i = 0; i < sizes.size(); ++i) {
        QPushButton *button = new QPushButton(this);
        button->setObjectName(QStringLiteral("sizeBtn"));
        button->setFixedSize(56, 56);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(QString::fromUtf8(sizeTips[i]));

        QIcon normal = Icons::strokeIcon(IconPath::WAVE, QColor("#1c1c1e"), QSize(38, 38), strokeWidths[i]);
        QIcon active = Icons::strokeIcon(IconPath::WAVE, QColor("#ffffff"), QSize(38, 38), strokeWidths[i]);
        button->setIcon(normal);
        button->setIconSize(QSize(38, 38));
        m_sizeIcons.append(IconPair{ normal, active });
        m_sizeButtons.append(button);

        connect(button, &QPushButton::clicked, this, [this, i, width = sizes.at(i)]() {
            selectOne(m_sizeButtons, m_sizeIcons, i);
            emit sizeSelected(width);
        });
        sizeRow->addWidget(button);
    }
    selectOne(m_sizeButtons, m_sizeIcons, 2); // 默认“中”
    sizeRow->addStretch(1);
    contentLayout()->addLayout(sizeRow);

    // ---------- 4. 清空本页 ----------
    QToolButton *clearPage = new QToolButton(this);
    clearPage->setObjectName(QStringLiteral("clearPage"));
    clearPage->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    clearPage->setIcon(Icons::strokeIcon(IconPath::CLEAR, QColor("#FF3B30"), QSize(28, 28), 2.15));
    clearPage->setIconSize(QSize(28, 28));
    clearPage->setText(QStringLiteral("清空本页内容"));
    clearPage->setCursor(Qt::PointingHandCursor);
    connect(clearPage, &QToolButton::clicked, this, &PenPanel::clearPageRequested);
    contentLayout()->addWidget(clearPage);
    contentLayout()->addStretch(1);
}

void PenPanel::selectOne(QVector<QPushButton *> &buttons,
                         const QVector<IconPair> &icons, int index)
{
    for (int i = 0; i < buttons.size(); ++i) {
        QPushButton *button = buttons.at(i);
        const bool on = (i == index);
        button->setProperty("active", QVariant(on));
        button->setIcon(on ? icons.at(i).active : icons.at(i).normal);
        button->style()->unpolish(button);
        button->style()->polish(button);
        button->update();
    }
}

void PenPanel::setSelectedBackground(int index)
{
    selectOne(m_bgButtons, m_bgIcons, index);
}
