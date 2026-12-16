#pragma once
// ============================================================================
//  Theme.h —— 主题调色板与全局样式管理
//  「爱电影 LoveFilm」视觉主题系统：深色霓虹 / 奶油晨光 / 薄荷汽水 三套皮肤
// ============================================================================
#include <QColor>
#include <QString>
#include <QVector>
#include <functional>

// 一套完整的界面配色方案（由 ThemeManager 统一管理，所有控件按需读取）
struct ThemePalette {
    QString id;          // 主题标识：midnight / cream / mint
    QString name;        // 主题中文名
    QString tagline;     // 主题一句话描述
    bool    dark = true; // 是否为深色主题

    QColor bg;           // 窗口主背景（渐变起点）
    QColor bg2;          // 窗口主背景（渐变终点）
    QColor panel;        // 侧边栏 / 面板底色
    QColor panelHi;      // 浮层 / 菜单 / 提示底色
    QColor card;         // 卡片底色
    QColor cardHover;    // 卡片悬停底色
    QColor canvas;       // 播放器画布底色

    QColor text;         // 主文字
    QColor subText;      // 次要文字
    QColor faint;        // 极弱文字 / 分组标题
    QColor border;       // 描边

    QColor accent;       // 主强调色（渐变起点）
    QColor accent2;      // 次强调色（渐变终点）
    QColor accent3;      // 点缀色
    QColor danger;       // 危险 / 删除
    QColor ok;           // 成功
};

class ThemeManager {
public:
    static ThemeManager& instance();
    static const ThemePalette& pal() { return instance().m_themes[instance().m_index]; }

    const QVector<ThemePalette>& themes() const { return m_themes; }
    int currentIndex() const { return m_index; }
    void setTheme(int index);

    // 生成全局 QSS（QLineEdit / QScrollBar / QMenu / QLabel 等标准控件）
    static QString globalStyleSheet(const ThemePalette& p);
    // 把颜色转成带透明度的 rgba() 字符串，便于写进 QSS
    static QString rgba(const QColor& c, int alpha);
    static QColor withAlpha(const QColor& c, int alpha);

    // 主题变化时回调（MainWindow 注册，用于整体刷新）
    std::function<void()> onChanged;

private:
    ThemeManager();
    QVector<ThemePalette> m_themes;
    int m_index = 0;
};
