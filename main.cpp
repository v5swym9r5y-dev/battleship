// ============================================================================
//  main.cpp —— 程序入口
//  「爱电影 LoveFilm」：基于 Qt 6 Widgets 的桌面视频播放器
//  编译环境：小熊猫 C++ 2.19（MinGW-w64 GCC 11.2.0）+ Qt 6.5.3
// ============================================================================
#include "MainWindow.h"

#include <QApplication>
#include <QFileInfo>
#include <QFont>
#include <QIcon>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LoveFilm"));
    app.setApplicationDisplayName(QStringLiteral("爱电影"));
    app.setOrganizationName(QStringLiteral("LoveFilm"));

    // 全局默认字体
    QFont f(QStringList{ "Microsoft YaHei UI", "Microsoft YaHei" }, -1);
    f.setPixelSize(13);
    app.setFont(f);

    // 窗口图标：优先使用多尺寸 app.ico，缺失时用内置矢量图标现画一个
    const QString icoPath = AppPaths::home() + QStringLiteral("/assets/app.ico");
    if (QFileInfo::exists(icoPath)) {
        app.setWindowIcon(QIcon(icoPath));
    } else {
        app.setWindowIcon(QIcon(iconPixmap(Icon::Play, 64, QColor("#FF4D8D"), 1.0)));
    }

    MainWindow w;
    w.show();
    return app.exec();
}
