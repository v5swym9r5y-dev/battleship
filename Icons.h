#pragma once
// ============================================================================
//  Icons.h —— 内置矢量图标库（全部用 QPainter 现画，无需任何图片资源）
// ============================================================================
#include <QColor>
#include <QPixmap>
#include <QRectF>
#include <QPainter>

enum class Icon {
    None,
    Play, Pause, Prev, Next, Reload,
    Heart, HeartFilled, Camera, Trash, Copy, Plus,
    Search, Clock, Film, Folder, Volume, VolumeMute,
    Fullscreen, ExitFullscreen, Back, Close, Min, Max,
    Shuffle, Repeat, RepeatOne, Grid, List, Palette, More,
    Check, Sparkle, ChevronRight, ChevronDown, Image, Info, Edit, Hanger
};

// 把图标画在 rect 区域内（图标设计网格为 24×24，自动缩放居中）
void drawIcon(QPainter& p, Icon icon, const QRectF& rect, const QColor& color);
// 生成图标位图（含 2x 高分屏采样）
QPixmap iconPixmap(Icon icon, int px, const QColor& color, qreal dpr = 2.0);
