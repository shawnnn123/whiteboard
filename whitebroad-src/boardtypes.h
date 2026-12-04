#ifndef BOARDTYPES_H
#define BOARDTYPES_H

#include <QIcon>
#include <QImage>
#include <QString>

/*
 * ============================================================
 * boardtypes.h —— 各个模块之间传递的“数据形状”
 * ============================================================
 *
 * 为什么需要这个文件？
 *   画笔面板、历史面板、主窗口都要用到“图标对”“历史条目”“缩略图”。
 *   如果把结构体写在某个界面类里面，别的类想用就得包含那个大头文件，
 *   依赖关系会变得混乱。这里只放纯数据（不含界面逻辑），谁都可以安全包含。
 *
 * 初学者提示：
 *   结构体（struct）就是一组打包在一起的变量。这里的结构体没有复杂函数，
 *   只负责“装数据”，真正干活的代码在各自的 .cpp 里。
 */

// 一个按钮在“未选中 / 选中”两种状态下分别显示哪个图标。
// 例如背景按钮：未选中是灰色方块，选中后外圈多一圈蓝色。
struct IconPair
{
    QIcon normal;   // 普通状态
    QIcon active;   // 选中状态
};

// 一条历史快照：把某一页的板书渲染成图片后存起来。
struct HistoryEntry
{
    QImage image;   // 快照图片
    QString time;   // 保存时刻，例如 "14:05"
    int page = 1;   // 来自第几页
};

// 幕布列表面板中的一张缩略图。
struct BoardThumb
{
    int page = 0;         // 页码（从 0 开始，界面上显示时 +1）
    QImage image;         // 缩略图
    bool active = false;  // 是否是当前正在显示的页
};

#endif // BOARDTYPES_H
