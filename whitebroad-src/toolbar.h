#ifndef TOOLBAR_H
#define TOOLBAR_H

#include <QWidget>
#include <QHash>
#include <QByteArray>

class QPushButton;

/*
 * ============================================================
 * toolbar.h —— 右侧竖排工具条
 * ============================================================
 *
 * 这一层只负责“按钮长什么样、点了哪个按钮”，不负责业务逻辑。
 * 例如按下“清空”后要做什么，由 MainWindow 决定。
 * 这种“界面发信号、上层做处理”的写法叫“关注点分离”，是 Qt 的核心习惯。
 */
class ToolBar : public QWidget
{
    Q_OBJECT

public:
    // 用枚举给按钮编号，比用字符串或魔法数字清晰得多
    enum Action {
        History,          // 历史板书
        Clear,            // 清空画布
        WhiteCurtain,     // 纯白幕布（单击查看，双击新建）
        CaptureCurtain,   // 截屏幕布（单击查看，双击新建）
        Away,             // 暂离画板
        Eraser,           // 橡皮
        Pen,              // 画笔
        Quit              // 退出
    };
    Q_ENUM(Action)

    explicit ToolBar(QWidget *parent = nullptr);

    // 高亮当前工具：0 = 无，1 = 画笔，2 = 橡皮
    void highlightTool(int tool);

signals:
    void actionTriggered(Action action);
    // 幕布按钮被双击：capture 为 true 表示新建截屏幕布
    void curtainDoubleClicked(bool capture);

protected:
    // 双击事件先到这里，我们把它翻译成 curtainDoubleClicked 信号
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QPushButton *addButton(const QString &svgPath, const QString &tip,
                           Action action, bool danger = false);
    void setButtonOn(QPushButton *button, bool on);

    QHash<Action, QPushButton *> m_buttons;
};

#endif // TOOLBAR_H
