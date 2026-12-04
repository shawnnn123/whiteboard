#ifndef ICONSET_H
#define ICONSET_H

#include <QString>

/*
 * ============================================================
 * iconset.h —— 所有 SVG 图标的“路径数据”集中放在这里
 * ============================================================
 *
 * SVG 里的 <path d="..."> 是一串绘图指令：M 是移动画笔，L 是画线，
 * A 是画圆弧，Z 是闭合图形。我们不用准备图片文件，直接把路径字符串
 * 交给 Icons::strokeIcon() 渲染成 QIcon（见 svgicons.h）。
 *
 * 想换图标？只改这里的字符串即可，界面代码完全不用动。
 */
namespace IconPath {

// 时钟箭头 —— 历史板书
const QString HISTORY = "M3 12a9 9 0 1 0 2.6-6.3 M3 4v5h5 M12 7v5l3.5 2";

// 垃圾桶 —— 清空画布
const QString CLEAR = "M3 6h18 M8 6V4a1 1 0 0 1 1-1h6a1 1 0 0 1 1 1v2 "
                      "M19 6l-1 14a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2L5 6 "
                      "M10 11v6 M14 11v6";

// 橡皮
const QString ERASER = "M20 20H8.5l-5-5a2 2 0 0 1 0-2.8L13.2 2.5a2 2 0 0 1 2.8 0 "
                       "l5 5a2 2 0 0 1 0 2.8L12.5 19 M6 10l7.5 7.5";

// 钢笔 —— 画笔
const QString PEN = "M12 20h9 M16.5 3.5a2.1 2.1 0 0 1 3 3L7 19l-4 1 1-4Z";

// 出门箭头 —— 退出
const QString QUIT = "M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4 "
                     "M16 17l5-5-5-5 M21 12H9";

// 显示器 —— 截屏背景
const QString COMPUTER = "M3 4h18v10H3z M12 14v4 M8 19h8";

// 波浪线 —— 笔画粗细（不同 stroke-width 得到不同粗细）
const QString WAVE = "M4 12c4-4 12 4 16 0";

// 加号 —— 新建幕布
const QString PLUS = "M12 5v14 M5 12h14";

// 眼睛 —— 暂离画板
const QString AWAY = "M2 12s3.6-6 10-6 10 6 10 6-3.6 6-10 6-10-6-10-6z "
                     "M12 15a3 3 0 1 0 0-6 3 3 0 0 0 0 6z";

} // namespace IconPath

#endif // ICONSET_H
