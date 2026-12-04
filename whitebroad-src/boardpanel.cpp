#include "boardpanel.h"

#include <QLabel>
#include <QToolButton>
#include <QGridLayout>
#include <QIcon>
#include <QPixmap>
#include <QLayoutItem>
#include <QStyle>
#include <QVariant>

BoardPanel::BoardPanel(QWidget *parent)
    : SidePanel(QStringLiteral("boardPanel"), parent, ChromeMetal)
{
    m_title = new QLabel(QStringLiteral("纯白幕布"), this);
    m_title->setObjectName(QStringLiteral("title"));
    contentLayout()->addWidget(m_title);

    m_empty = new QLabel(this);
    m_empty->setObjectName(QStringLiteral("sub"));
    m_empty->setWordWrap(true);
    m_empty->hide();
    contentLayout()->addWidget(m_empty);

    m_grid = new QGridLayout();
    m_grid->setSpacing(8);
    contentLayout()->addLayout(m_grid);
    contentLayout()->addStretch(1);
}

void BoardPanel::showItems(const QString &title, const QVector<BoardThumb> &items,
                           int cap, bool capture)
{
    // 先清空旧控件。QLayoutItem 是布局里的“占位项”，要连它一起删掉。
    while (QLayoutItem *item = m_grid->takeAt(0)) {
        if (item->widget())
            delete item->widget();
        delete item;
    }

    m_title->setText(QStringLiteral("%1（%2/%3）").arg(title).arg(items.size()).arg(cap));
    m_empty->setText(capture ? QStringLiteral("暂无截屏幕布")
                             : QStringLiteral("暂无纯白幕布"));
    m_empty->setVisible(items.isEmpty());

    for (int i = 0; i < items.size(); ++i) {
        const BoardThumb &thumb = items.at(i);

        QToolButton *button = new QToolButton(this);
        button->setObjectName(QStringLiteral("pageBtn"));
        button->setFixedSize(160, 104);
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIconSize(QSize(152, 74));
        button->setCursor(Qt::PointingHandCursor);
        button->setText(QString::number(thumb.page + 1));
        button->setIcon(QIcon(QPixmap::fromImage(thumb.image)));
        button->setProperty("active", QVariant(thumb.active));
        button->style()->unpolish(button);
        button->style()->polish(button);

        // 捕获页码值：点击时直接把页号发回主窗口
        connect(button, &QToolButton::clicked, this,
                [this, page = thumb.page]() { emit pageSelected(page); });
        m_grid->addWidget(button, i / 2, i % 2);
    }
}
