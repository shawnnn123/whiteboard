#include "historypanel.h"

#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>
#include <QIcon>
#include <QPixmap>
#include <QLayoutItem>

HistoryPanel::HistoryPanel(QWidget *parent)
    : SidePanel(QStringLiteral("histPanel"), parent, ChromeMetal)
{
    QLabel *title = new QLabel(QStringLiteral("历史板书"), this);
    title->setObjectName(QStringLiteral("title"));
    contentLayout()->addWidget(title);

    m_list = new QVBoxLayout();
    m_list->setSpacing(10);
    contentLayout()->addLayout(m_list);
    contentLayout()->addStretch(1);
}

void HistoryPanel::showEntries(const QVector<HistoryEntry> &entries)
{
    while (QLayoutItem *item = m_list->takeAt(0)) {
        if (item->widget())
            delete item->widget();
        delete item;
    }

    if (entries.isEmpty()) {
        QLabel *empty = new QLabel(
            QStringLiteral("暂无历史板书<br>清空画布或退出时会自动保存快照"), this);
        empty->setObjectName(QStringLiteral("sub"));
        empty->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
        empty->setWordWrap(true);
        m_list->addWidget(empty);
        return;
    }

    for (int i = 0; i < entries.size(); ++i) {
        const HistoryEntry &entry = entries.at(i);

        QToolButton *button = new QToolButton(this);
        button->setObjectName(QStringLiteral("histItem"));
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIconSize(QSize(320, 200));
        button->setIcon(QIcon(QPixmap::fromImage(
            entry.image.scaled(320, 200, Qt::KeepAspectRatio, Qt::SmoothTransformation))));
        button->setText(QStringLiteral("第%1页 · %2").arg(entry.page).arg(entry.time));
        button->setCursor(Qt::PointingHandCursor);

        // 整条记录按值捕获，点击时原样发回主窗口
        connect(button, &QToolButton::clicked, this,
                [this, entry]() { emit entrySelected(entry); });
        m_list->addWidget(button);
    }
}
