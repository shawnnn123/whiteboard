#include "toolbar.h"
#include "iconset.h"
#include "svgicons.h"

#include <QPushButton>
#include <QVBoxLayout>
#include <QEvent>
#include <QApplication>
#include <QStyle>
#include <QVariant>

ToolBar::ToolBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("toolbar"));

    // 工具栏整体：圆角半透明卡片。按钮透明，悬停才出现底色；
    // 选中（active=true）时底色变蓝、图标由深色换成白色。
    setStyleSheet(QStringLiteral(
        "QWidget#toolbar { background:rgba(255,255,255,0.88); border-radius:18px;"
        "  border:1px solid rgba(60,60,67,0.12); }"
        "QPushButton[toolBtn=\"true\"] { border:0; border-radius:10px; background:transparent; }"
        "QPushButton[toolBtn=\"true\"]:hover { background:rgba(120,120,128,0.12); }"
        "QPushButton[toolBtn=\"true\"]:pressed { background:rgba(120,120,128,0.20); }"
        "QPushButton[toolBtn=\"true\"][active=\"true\"] { background:#007AFF; }"
        "QPushButton[toolBtn=\"true\"][danger=\"true\"]:hover { background:rgba(255,59,48,0.12); }"
    ));

    // 工具栏只有屏幕高度的 1/3，所以间距压紧：8 个 40px 按钮刚好放下。
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 8, 6, 8);
    layout->setSpacing(2);

    addButton(IconPath::HISTORY,  QStringLiteral("历史板书"), History);
    addButton(IconPath::CLEAR,    QStringLiteral("清空画布"), Clear);
    addButton(IconPath::PLUS,     QStringLiteral("单击查看纯白幕布，双击新建"), WhiteCurtain);
    addButton(IconPath::COMPUTER, QStringLiteral("单击查看截屏幕布，双击新建"), CaptureCurtain);
    addButton(IconPath::AWAY,     QStringLiteral("暂离画板（可更换截屏背景）"), Away);
    addButton(IconPath::ERASER,   QStringLiteral("橡皮"), Eraser);
    addButton(IconPath::PEN,      QStringLiteral("画笔（再点一次调整笔迹）"), Pen);
    addButton(IconPath::QUIT,     QStringLiteral("退出"), Quit, true);

    // 只有两个幕布按钮需要识别双击
    m_buttons.value(WhiteCurtain)->installEventFilter(this);
    m_buttons.value(CaptureCurtain)->installEventFilter(this);
}

QPushButton *ToolBar::addButton(const QString &svgPath, const QString &tip,
                                Action action, bool danger)
{
    QPushButton *button = new QPushButton(this);
    button->setProperty("toolBtn", true);
    if (danger)
        button->setProperty("danger", true);
    button->setFixedSize(40, 40);
    button->setCursor(Qt::PointingHandCursor);
    button->setToolTip(tip);

    // 每种图标都渲染两份：深色版给普通状态，白色版给蓝底选中状态。
    const QIcon normal = Icons::strokeIcon(svgPath, QColor("#1c1c1e"), QSize(32, 32), 2.35);
    const QIcon active = Icons::strokeIcon(svgPath, QColor("#ffffff"), QSize(32, 32), 2.35);
    button->setIcon(normal);
    button->setIconSize(QSize(32, 32));
    button->setProperty("icoNormal", QVariant::fromValue(normal));
    button->setProperty("icoActive", QVariant::fromValue(active));

    m_buttons.insert(action, button);
    layout()->addWidget(button);

    // lambda 捕获 action 的值，点击时就能知道自己对应哪个按钮
    connect(button, &QPushButton::clicked, this,
            [this, action]() { emit actionTriggered(action); });
    return button;
}

void ToolBar::setButtonOn(QPushButton *button, bool on)
{
    button->setProperty("active", QVariant(on));
    button->setIcon(on ? button->property("icoActive").value<QIcon>()
                       : button->property("icoNormal").value<QIcon>());

    // 动态属性变化后必须 unpolish/polish，QSS 才会重新计算样式
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->update();
}

void ToolBar::highlightTool(int tool)
{
    setButtonOn(m_buttons.value(Pen), tool == 1);
    setButtonOn(m_buttons.value(Eraser), tool == 2);
}

bool ToolBar::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonDblClick) {
        if (watched == m_buttons.value(WhiteCurtain)) {
            emit curtainDoubleClicked(false);
            return true;
        }
        if (watched == m_buttons.value(CaptureCurtain)) {
            emit curtainDoubleClicked(true);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
