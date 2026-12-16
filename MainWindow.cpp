#include "MainWindow.h"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QScrollArea>
#include <QSizeGrip>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

// ===========================================================================
//  内部使用的小控件
// ===========================================================================
namespace {

// 圆角面板：Side = 侧边栏底色 + 右侧分隔线；Round = 圆角卡片
class PanelCard : public QWidget {
public:
    enum Kind { Side, Round };
    PanelCard(Kind kind, int radius = 20, QWidget* parent = nullptr)
        : QWidget(parent), m_kind(kind), m_radius(radius) {}

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = rect();
        if (m_kind == Side) {
            p.fillRect(r, PAL().panel);
            p.setPen(QPen(PAL().border, 1));
            p.drawLine(QPointF(r.right() - 0.5, 0), QPointF(r.right() - 0.5, r.height()));
        } else {
            p.setPen(QPen(PAL().border, 1));
            p.setBrush(PAL().card);
            p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), m_radius, m_radius);
        }
    }

private:
    Kind m_kind;
    int m_radius;
};

// 品牌标识：渐变小方块 + 播放三角 + 小星星
class LogoMark : public QWidget {
public:
    explicit LogoMark(QWidget* parent = nullptr) : QWidget(parent) { setFixedSize(42, 42); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
        QLinearGradient g(r.topLeft(), r.bottomRight());
        g.setColorAt(0.0, PAL().accent);
        g.setColorAt(1.0, PAL().accent2);
        p.setPen(Qt::NoPen);
        p.setBrush(g);
        p.drawRoundedRect(r, 13, 13);
        // 顶部高光
        QRadialGradient hl(r.center().x() - 8, r.center().y() - 14, 32);
        hl.setColorAt(0.0, QColor(255, 255, 255, 80));
        hl.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.setBrush(hl);
        p.drawRoundedRect(r, 13, 13);
        drawIcon(p, Icon::Play, QRectF(r.left() + 12, r.top() + 11, 20, 20), Qt::white);
        drawIcon(p, Icon::Sparkle, QRectF(r.right() - 16, r.top() + 3, 12, 12), QColor(255, 255, 255, 230));
    }
};

// 空状态：大图标 + 标题 + 说明 + 行动按钮
class EmptyState : public QWidget {
public:
    EmptyState(Icon icon, const QString& title, const QString& hint, const QString& btnText, QWidget* parent = nullptr)
        : QWidget(parent), m_icon(icon), m_title(title), m_hint(hint) {
        setMinimumHeight(360);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        m_btn = new PillButton(btnText, Icon::None, PillStyle::Primary, this);
        m_btn->setFixedHeight(38);
        m_btn->setFont(uiFont(13.5, 600));
        connect(m_btn, &QAbstractButton::clicked, this, [this]() { if (onAction) onAction(); });
    }
    void setContent(const QString& title, const QString& hint) {
        if (m_title == title && m_hint == hint) return;
        m_title = title; m_hint = hint; update();
    }
    void setButtonText(const QString& t) { m_btn->setText(t); m_btn->adjustSize(); }
    std::function<void()> onAction;
    PillButton* m_btn = nullptr;

protected:
    void resizeEvent(QResizeEvent* e) override {
        QWidget::resizeEvent(e);
        m_btn->adjustSize();
        m_btn->move((width() - m_btn->width()) / 2, height() / 2 + 70);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const qreal cx = width() / 2.0, cy = height() / 2.0;
        // 图标圆环
        p.setPen(Qt::NoPen);
        p.setBrush(ThemeManager::withAlpha(PAL().accent, 20));
        p.drawEllipse(QPointF(cx, cy - 76), 58, 58);
        p.setBrush(ThemeManager::withAlpha(PAL().accent2, 34));
        p.drawEllipse(QPointF(cx, cy - 76), 42, 42);
        drawIcon(p, m_icon, QRectF(cx - 19, cy - 95, 38, 38), PAL().accent);
        // 小星星点缀
        drawIcon(p, Icon::Sparkle, QRectF(cx + 44, cy - 118, 14, 14), ThemeManager::withAlpha(PAL().accent2, 170));
        drawIcon(p, Icon::Sparkle, QRectF(cx - 58, cy - 56, 10, 10), ThemeManager::withAlpha(PAL().accent, 150));

        p.setFont(uiFont(17, 700));
        p.setPen(PAL().text);
        p.drawText(QRectF(20, cy - 12, width() - 40, 28), Qt::AlignCenter, m_title);
        p.setFont(uiFont(12.5));
        p.setPen(PAL().subText);
        p.drawText(QRectF(width() / 2.0 - 230, cy + 18, 460, 44), Qt::AlignHCenter | Qt::TextWordWrap, m_hint);
    }

private:
    Icon m_icon;
    QString m_title, m_hint;
};

// 统一的透明滚动区域
QScrollArea* makeScroll(QWidget* content) {
    QScrollArea* s = new QScrollArea;
    s->setObjectName("plainScroll");
    s->setWidgetResizable(true);
    s->setFrameShape(QFrame::NoFrame);
    s->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    s->setWidget(content);
    s->setStyleSheet("QScrollArea { background: transparent; border: none; }");
    s->viewport()->setAutoFillBackground(false);
    content->setAutoFillBackground(false);
    return s;
}

QLabel* makeLabel(const QString& text, const QString& objName) {
    QLabel* l = new QLabel(text);
    l->setObjectName(objName);
    return l;
}

void clearLayout(QLayout* lay) {
    while (QLayoutItem* item = lay->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
        delete item;
    }
}

} // namespace

// ===========================================================================
//  构造 / 析构
// ===========================================================================
MainWindow::MainWindow(QWidget* parent) : QWidget(parent) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setWindowTitle(QStringLiteral("爱电影 LoveFilm"));
    setMinimumSize(1180, 760);
    resize(1360, 846);
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus);

    AppPaths::ensureDirs();
    m_lib = new LibraryManager(AppPaths::dataDir(), AppPaths::videosDir(), this);
    m_cap = new CaptureManager(AppPaths::snapshotsDir(), this);
    m_cap->load();
    m_engine = new PlayerEngine(this);

    buildUi();

    // ---- 引擎事件 ----
    wireEngine();

    // ---- 媒体库事件 ----
    m_lib->onLibraryChanged = [this]() { refreshAll(); };
    m_lib->onImportProgress = [this](int done, int total, const QString& name) {
        m_toast->showSticky(QStringLiteral("正在导入 %1/%2 · %3").arg(done + 1).arg(total).arg(name));
    };
    m_lib->onNotice = [this](const QString& msg) { showToast(msg); };

    // ---- 相册事件 ----
    m_cap->onChanged = [this]() { refreshGallery(); refreshSidebar(); };

    // ---- 主题事件 ----
    ThemeManager::instance().onChanged = [this]() { applyTheme(); };
    applyTheme();

    // ---- 首次加载 ----
    m_lib->loadOrInit();
    refreshAll();
    updateTimeLabels(0, 0);
    goPage(PageLibrary);
}

MainWindow::~MainWindow() = default;

bool MainWindow::isOnPlayerPage() const {
    return m_stack && m_stack->currentWidget() == m_pagePlayer;
}

// ===========================================================================
//  界面构建
// ===========================================================================
void MainWindow::buildUi() {
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    QHBoxLayout* body = new QHBoxLayout;
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);

    m_sideBar = buildSidebar();
    body->addWidget(m_sideBar);

    QVBoxLayout* mainCol = new QVBoxLayout;
    mainCol->setContentsMargins(0, 0, 0, 0);
    mainCol->setSpacing(0);

    m_titleBar = buildTitleBar();
    mainCol->addWidget(m_titleBar);

    m_stack = new QStackedWidget(this);
    m_pageLib = buildLibraryPage();
    m_pageFav = buildFavoritesPage();
    m_pageGallery = buildGalleryPage();
    m_pagePlayer = buildPlayerPage();
    m_stack->addWidget(m_pageLib);      // 0
    m_stack->addWidget(m_pageFav);      // 1
    m_stack->addWidget(m_pageGallery);  // 2
    m_stack->addWidget(m_pagePlayer);   // 3
    mainCol->addWidget(m_stack, 1);

    body->addLayout(mainCol, 1);
    root->addLayout(body, 1);

    m_toast = new ToastBar(this);

    // 窗口右下角拖拽调整大小
    m_grip = new QSizeGrip(this);
    m_grip->setFixedSize(18, 18);
    m_grip->move(width() - 18, height() - 18);
    m_grip->raise();

    // 队列音柱动画
    m_queueTimer = new QTimer(this);
    m_queueTimer->setInterval(40);
    connect(m_queueTimer, &QTimer::timeout, this, [this]() {
        m_queuePhase += 0.16;
        for (QueueRow* row : m_queueRows) row->setPhase(m_queuePhase);
    });
    m_queueTimer->start();
}

QWidget* MainWindow::buildSidebar() {
    PanelCard* w = new PanelCard(PanelCard::Side, 0, this);
    w->setFixedWidth(230);

    QVBoxLayout* v = new QVBoxLayout(w);
    v->setContentsMargins(16, 0, 16, 18);
    v->setSpacing(4);

    // ---- Logo ----
    QHBoxLayout* logoRow = new QHBoxLayout;
    logoRow->setContentsMargins(4, 0, 0, 0);
    logoRow->setSpacing(11);
    LogoMark* mark = new LogoMark(w);
    QVBoxLayout* lv = new QVBoxLayout;
    lv->setSpacing(1);
    QLabel* t1 = new QLabel(QStringLiteral("爱电影"), w);
    t1->setObjectName("logoTitle");
    QLabel* t2 = new QLabel(QStringLiteral("LOVE FILM"), w);
    t2->setObjectName("logoSub");
    lv->addWidget(t1);
    lv->addWidget(t2);
    logoRow->addWidget(mark);
    logoRow->addLayout(lv);
    logoRow->addStretch(1);
    v->addSpacing(15);
    v->addLayout(logoRow);
    v->addSpacing(18);

    // ---- 发现 ----
    QLabel* sec1 = new QLabel(QStringLiteral("发 现"), w);
    sec1->setObjectName("sidebarLabel");
    sec1->setContentsMargins(10, 0, 0, 4);
    v->addWidget(sec1);
    v->addSpacing(4);

    m_navLibrary = new NavItem(Icon::Film, QStringLiteral("媒体库"), w);
    m_navFav = new NavItem(Icon::Heart, QStringLiteral("我的收藏"), w);
    m_navGallery = new NavItem(Icon::Camera, QStringLiteral("抓帧相册"), w);
    m_navLibrary->setToolTip(QStringLiteral("查看全部影片"));
    m_navFav->setToolTip(QStringLiteral("查看收藏列表"));
    m_navGallery->setToolTip(QStringLiteral("查看抓帧相册"));
    v->addWidget(m_navLibrary);
    v->addWidget(m_navFav);
    v->addWidget(m_navGallery);
    connect(m_navLibrary, &QAbstractButton::clicked, this, [this]() { goPage(PageLibrary); });
    connect(m_navFav, &QAbstractButton::clicked, this, [this]() { goPage(PageFavorites); });
    connect(m_navGallery, &QAbstractButton::clicked, this, [this]() { goPage(PageGallery); });

    v->addSpacing(18);

    // ---- 氛围主题 ----
    QLabel* sec2 = new QLabel(QStringLiteral("氛 围 主 题"), w);
    sec2->setObjectName("sidebarLabel");
    sec2->setContentsMargins(10, 0, 0, 4);
    v->addWidget(sec2);
    v->addSpacing(4);

    const auto& themes = ThemeManager::instance().themes();
    for (int i = 0; i < themes.size(); ++i) {
        ThemeChip* chip = new ThemeChip(themes.at(i), i, w);
        chip->setChecked(i == ThemeManager::instance().currentIndex());
        chip->setToolTip(QStringLiteral("%1 · %2").arg(themes.at(i).name, themes.at(i).tagline));
        connect(chip, &QAbstractButton::clicked, this, [this, i]() {
            ThemeManager::instance().setTheme(i);
            showToast(QStringLiteral("已切换主题 · %1").arg(PAL().name));
        });
        v->addWidget(chip);
        m_themeChips.append(chip);
    }

    v->addStretch(1);

    QLabel* hint = new QLabel(QStringLiteral("把视频文件拖进窗口\n也能直接导入片库"), w);
    hint->setObjectName("hintLabel");
    hint->setAlignment(Qt::AlignCenter);
    v->addWidget(hint);
    v->addSpacing(8);

    m_importBtn = new PillButton(QStringLiteral("导入视频"), Icon::Plus, PillStyle::Primary, w);
    m_importBtn->setFixedHeight(44);
    m_importBtn->setIconSize(17);
    m_importBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_importBtn->setToolTip(QStringLiteral("从电脑中选择视频加入片库"));
    connect(m_importBtn, &QAbstractButton::clicked, this, [this]() { importVideos(); });
    v->addWidget(m_importBtn);

    return w;
}

QWidget* MainWindow::buildTitleBar() {
    QWidget* w = new QWidget(this);
    w->setFixedHeight(74);
    w->installEventFilter(this);
    w->setCursor(Qt::ArrowCursor);

    QHBoxLayout* h = new QHBoxLayout(w);
    h->setContentsMargins(26, 0, 14, 0);
    h->setSpacing(6);

    m_search = new SearchBox(w);
    m_search->setFixedWidth(310);
    m_search->setPlaceholderText(QStringLiteral("搜索片名 / 类型 / 格式…"));
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString& text) { onSearchChanged(text); });
    h->addWidget(m_search);

    h->addStretch(1);

    m_btnMin = new IconButton(Icon::Min, 18, w);
    m_btnMax = new IconButton(Icon::Max, 17, w);
    m_btnClose = new IconButton(Icon::Close, 17, w);
    m_btnMin->setFixedSize(42, 34);
    m_btnMax->setFixedSize(42, 34);
    m_btnClose->setFixedSize(42, 34);
    for (IconButton* b : { m_btnMin, m_btnMax, m_btnClose }) {
        b->setRounded(false);
        b->setCustomColors(PAL().subText, PAL().text, PAL().text);
    }
    m_btnClose->setCustomColors(PAL().subText, Qt::white, Qt::white);
    m_btnClose->setHoverBg(PAL().danger);
    m_btnMin->setToolTip(QStringLiteral("最小化"));
    m_btnMax->setToolTip(QStringLiteral("最大化 / 还原"));
    m_btnClose->setToolTip(QStringLiteral("关闭"));
    connect(m_btnMin, &QAbstractButton::clicked, this, [this]() { showMinimized(); });
    connect(m_btnMax, &QAbstractButton::clicked, this, [this]() { toggleMaximize(); });
    connect(m_btnClose, &QAbstractButton::clicked, this, [this]() { close(); });
    h->addSpacing(4);
    h->addWidget(m_btnMin);
    h->addWidget(m_btnMax);
    h->addWidget(m_btnClose);

    return w;
}

QWidget* MainWindow::wrapScroll(QWidget* content) {
    return makeScroll(content);
}

QWidget* MainWindow::buildLibraryPage() {
    QWidget* page = new QWidget(this);
    QVBoxLayout* v = new QVBoxLayout(page);
    v->setContentsMargins(26, 4, 20, 0);
    v->setSpacing(0);

    // 今日推荐横幅
    m_hero = new HeroBanner(page);
    m_hero->onPlay = [this](const QString& id) { playById(id, true); };
    m_hero->onNext = [this]() { ++m_heroIndex; updateHero(); };
    v->addWidget(m_hero);
    v->addSpacing(16);

    // 标题行
    QHBoxLayout* head = new QHBoxLayout;
    head->setSpacing(8);
    QVBoxLayout* hl = new QVBoxLayout;
    hl->setSpacing(2);
    QLabel* title = makeLabel(QStringLiteral("全部影片"), "listTitle");
    m_libStats = makeLabel(QString(), "metaLabel");
    hl->addWidget(title);
    hl->addWidget(m_libStats);
    head->addLayout(hl);
    head->addStretch(1);

    m_sortBtn = new PillButton(QStringLiteral("排序 · 最近添加"), Icon::ChevronDown, PillStyle::Outline, page);
    m_sortBtn->setFixedHeight(36);
    m_sortBtn->setFont(uiFont(12.5, 600));
    m_sortBtn->setIconSize(14);
    m_sortBtn->setHorizontalPadding(14);
    m_sortBtn->setToolTip(QStringLiteral("切换排序方式"));
    connect(m_sortBtn, &QAbstractButton::clicked, this, [this]() { cycleSort(); });
    head->addWidget(m_sortBtn);
    head->addSpacing(4);

    m_viewGridBtn = new IconButton(Icon::Grid, 17, page);
    m_viewGridBtn->setFixedSize(36, 36);
    m_viewGridBtn->setRounded(false);
    m_viewGridBtn->setCheckable(true);
    m_viewGridBtn->setChecked(true);
    m_viewGridBtn->setAccentHover(true);
    m_viewGridBtn->setToolTip(QStringLiteral("海报视图"));
    connect(m_viewGridBtn, &QAbstractButton::clicked, this, [this]() { setListView(false); });

    m_viewListBtn = new IconButton(Icon::List, 17, page);
    m_viewListBtn->setFixedSize(36, 36);
    m_viewListBtn->setRounded(false);
    m_viewListBtn->setCheckable(true);
    m_viewListBtn->setAccentHover(true);
    m_viewListBtn->setToolTip(QStringLiteral("列表视图"));
    connect(m_viewListBtn, &QAbstractButton::clicked, this, [this]() { setListView(true); });

    head->addWidget(m_viewGridBtn);
    head->addWidget(m_viewListBtn);
    v->addLayout(head);
    v->addSpacing(12);

    // 滚动内容
    QWidget* content = new QWidget;
    QVBoxLayout* cl = new QVBoxLayout(content);
    cl->setContentsMargins(0, 0, 4, 16);
    cl->setSpacing(0);

    m_libGridHost = new QWidget(content);
    m_libGrid = new QGridLayout(m_libGridHost);
    m_libGrid->setContentsMargins(0, 0, 0, 0);
    m_libGrid->setHorizontalSpacing(16);
    m_libGrid->setVerticalSpacing(16);
    m_libGrid->setAlignment(Qt::AlignTop);
    for (int c = 0; c < 3; ++c) m_libGrid->setColumnStretch(c, 1);

    m_libListHost = new QWidget(content);
    m_libList = new QVBoxLayout(m_libListHost);
    m_libList->setContentsMargins(0, 0, 0, 0);
    m_libList->setSpacing(10);
    m_libList->setAlignment(Qt::AlignTop);

    EmptyState* empty = new EmptyState(Icon::Film, QStringLiteral("媒体库还是空的"),
                                       QStringLiteral("点击左侧「导入视频」，或直接把视频文件拖进窗口，开启你的私人影院"),
                                       QStringLiteral("导入视频"), content);
    empty->onAction = [this]() { importVideos(); };
    m_libEmpty = empty;

    cl->addWidget(m_libGridHost);
    cl->addWidget(m_libListHost);
    cl->addWidget(m_libEmpty);
    cl->addStretch(1);

    v->addWidget(wrapScroll(content), 1);
    return page;
}

QWidget* MainWindow::buildFavoritesPage() {
    QWidget* page = new QWidget(this);
    QVBoxLayout* v = new QVBoxLayout(page);
    v->setContentsMargins(26, 22, 20, 0);
    v->setSpacing(0);

    QLabel* t = makeLabel(QStringLiteral("我的收藏"), "pageTitle");
    QLabel* sub = makeLabel(QStringLiteral("把心动的片子都收进来，随时重温 ✨"), "pageSub");
    m_favStats = makeLabel(QString(), "metaLabel");
    v->addWidget(t);
    v->addSpacing(4);
    v->addWidget(sub);
    v->addSpacing(8);
    v->addWidget(m_favStats);
    v->addSpacing(14);

    QWidget* content = new QWidget;
    QVBoxLayout* cl = new QVBoxLayout(content);
    cl->setContentsMargins(0, 0, 4, 16);
    cl->setSpacing(0);

    m_favGridHost = new QWidget(content);
    m_favGrid = new QGridLayout(m_favGridHost);
    m_favGrid->setContentsMargins(0, 0, 0, 0);
    m_favGrid->setHorizontalSpacing(16);
    m_favGrid->setVerticalSpacing(16);
    m_favGrid->setAlignment(Qt::AlignTop);
    for (int c = 0; c < 3; ++c) m_favGrid->setColumnStretch(c, 1);

    EmptyState* empty = new EmptyState(Icon::Heart, QStringLiteral("还没有收藏任何影片"),
                                       QStringLiteral("看到喜欢的影片，点一下封面右上角的 ♥ 把它留在这里"),
                                       QStringLiteral("去媒体库逛逛"), content);
    empty->onAction = [this]() { goPage(PageLibrary); };
    m_favEmpty = empty;

    cl->addWidget(m_favGridHost);
    cl->addWidget(m_favEmpty);
    cl->addStretch(1);

    v->addWidget(wrapScroll(content), 1);
    return page;
}

QWidget* MainWindow::buildGalleryPage() {
    QWidget* page = new QWidget(this);
    QVBoxLayout* v = new QVBoxLayout(page);
    v->setContentsMargins(26, 22, 20, 0);
    v->setSpacing(0);

    QHBoxLayout* head = new QHBoxLayout;
    head->setSpacing(10);
    QVBoxLayout* hl = new QVBoxLayout;
    hl->setSpacing(4);
    QLabel* t = makeLabel(QStringLiteral("抓帧相册"), "pageTitle");
    QLabel* sub = makeLabel(QStringLiteral("播放时点一下「抓帧」，把惊艳的那一帧定格成壁纸"), "pageSub");
    hl->addWidget(t);
    hl->addWidget(sub);
    head->addLayout(hl);
    head->addStretch(1);

    PillButton* openDir = new PillButton(QStringLiteral("打开相册文件夹"), Icon::Folder, PillStyle::Outline, page);
    openDir->setFixedHeight(36);
    openDir->setFont(uiFont(12.5, 600));
    openDir->setIconSize(15);
    openDir->setHorizontalPadding(14);
    connect(openDir, &QAbstractButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(AppPaths::snapshotsDir()));
    });
    head->addWidget(openDir, 0, Qt::AlignVCenter);
    v->addLayout(head);
    v->addSpacing(8);

    m_galStats = makeLabel(QString(), "metaLabel");
    v->addWidget(m_galStats);
    v->addSpacing(14);

    QWidget* content = new QWidget;
    QVBoxLayout* cl = new QVBoxLayout(content);
    cl->setContentsMargins(0, 0, 4, 16);
    cl->setSpacing(0);

    m_galGridHost = new QWidget(content);
    m_galGrid = new QGridLayout(m_galGridHost);
    m_galGrid->setContentsMargins(0, 0, 0, 0);
    m_galGrid->setHorizontalSpacing(16);
    m_galGrid->setVerticalSpacing(16);
    m_galGrid->setAlignment(Qt::AlignTop);
    for (int c = 0; c < 3; ++c) m_galGrid->setColumnStretch(c, 1);

    EmptyState* empty = new EmptyState(Icon::Camera, QStringLiteral("相册里还没有抓帧"),
                                       QStringLiteral("播放影片时点击控制栏上的「抓帧」，当前画面会自动保存到这里"),
                                       QStringLiteral("去媒体库挑一部"), content);
    empty->onAction = [this]() { goPage(PageLibrary); };
    m_galEmpty = empty;

    cl->addWidget(m_galGridHost);
    cl->addWidget(m_galEmpty);
    cl->addStretch(1);

    v->addWidget(wrapScroll(content), 1);
    return page;
}

QWidget* MainWindow::buildPlayerPage() {
    QWidget* page = new QWidget(this);
    QHBoxLayout* h = new QHBoxLayout(page);
    h->setContentsMargins(26, 4, 20, 18);
    h->setSpacing(16);

    // ---------------- 左列：标题 + 画布 + 控制条 ----------------
    QVBoxLayout* left = new QVBoxLayout;
    left->setSpacing(10);

    QHBoxLayout* top = new QHBoxLayout;
    top->setSpacing(6);
    m_btnBack = new IconButton(Icon::Back, 20, page);
    m_btnBack->setFixedSize(40, 40);
    m_btnBack->setToolTip(QStringLiteral("返回媒体库"));
    connect(m_btnBack, &QAbstractButton::clicked, this, [this]() { goPage(PageLibrary); });
    top->addWidget(m_btnBack);

    QVBoxLayout* tt = new QVBoxLayout;
    tt->setSpacing(1);
    m_playerTitle = makeLabel(QStringLiteral("还没有正在播放的影片"), "playerTitle");
    m_playerTitle->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_playerMeta = makeLabel(QString(), "metaLabel");
    tt->addWidget(m_playerTitle);
    tt->addWidget(m_playerMeta);
    top->addLayout(tt, 1);

    m_btnFav = new IconButton(Icon::Heart, 19, page);
    m_btnFav->setFixedSize(40, 40);
    m_btnFav->setCheckable(true);
    m_btnFav->setCustomColors(PAL().subText, PAL().accent, PAL().accent);
    m_btnFav->setAccentHover(true);
    m_btnFav->setToolTip(QStringLiteral("收藏 / 取消收藏"));
    connect(m_btnFav, &QAbstractButton::clicked, this, [this]() {
        if (!m_currentId.isEmpty()) toggleFavorite(m_currentId);
    });
    top->addWidget(m_btnFav);
    left->addLayout(top);

    m_canvas = new VideoCanvas(page);
    m_canvas->setMinimumHeight(300);
    m_canvas->onClick = [this]() { togglePlayPause(); };
    m_canvas->onDoubleClick = [this]() { toggleFullscreen(); };
    left->addWidget(m_canvas, 1);

    // 控制条
    PanelCard* ctrl = new PanelCard(PanelCard::Round, 22, page);
    ctrl->setFixedHeight(162);
    QVBoxLayout* cv = new QVBoxLayout(ctrl);
    cv->setContentsMargins(16, 6, 16, 12);
    cv->setSpacing(2);

    m_timeline = new TimelineSlider(ctrl);
    m_timeline->onSeek = [this](qint64 ms) {
        if (m_currentId.isEmpty()) return;
        m_engine->seek(ms);
        updateTimeLabels(ms, m_engine->duration());
    };
    m_timeline->onDraggingChanged = [this](bool dragging) { m_scrubbing = dragging; };
    cv->addWidget(m_timeline);

    // 第二行：时间信息 + 传输按钮 + 抓帧
    QHBoxLayout* r2 = new QHBoxLayout;
    r2->setSpacing(6);
    m_timeLabel = new QLabel(ctrl);
    m_timeLabel->setTextFormat(Qt::RichText);
    m_timeLabel->setMinimumWidth(112);
    m_timeLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_timeInfoLabel = makeLabel(QString(), "metaLabel");
    r2->addWidget(m_timeLabel);
    r2->addSpacing(2);
    r2->addWidget(m_timeInfoLabel);
    r2->addStretch(1);

    m_btnPrev = new IconButton(Icon::Prev, 20, ctrl);
    m_btnPrev->setFixedSize(38, 38);
    m_btnPrev->setToolTip(QStringLiteral("上一部"));
    connect(m_btnPrev, &QAbstractButton::clicked, this, [this]() { playPrev(); });

    m_btnPlay = new PlayButton(ctrl);
    connect(m_btnPlay, &QAbstractButton::clicked, this, [this]() { togglePlayPause(); });

    m_btnNext = new IconButton(Icon::Next, 20, ctrl);
    m_btnNext->setFixedSize(38, 38);
    m_btnNext->setToolTip(QStringLiteral("下一部"));
    connect(m_btnNext, &QAbstractButton::clicked, this, [this]() { playNext(false); });

    m_btnReload = new IconButton(Icon::Reload, 19, ctrl);
    m_btnReload->setFixedSize(38, 38);
    m_btnReload->setToolTip(QStringLiteral("重新加载（从头开始）"));
    connect(m_btnReload, &QAbstractButton::clicked, this, [this]() { reloadCurrent(); });

    r2->addWidget(m_btnPrev);
    r2->addWidget(m_btnPlay);
    r2->addWidget(m_btnNext);
    r2->addWidget(m_btnReload);
    r2->addStretch(1);

    m_captureBtn = new PillButton(QStringLiteral("抓帧"), Icon::Camera, PillStyle::Primary, ctrl);
    m_captureBtn->setFixedHeight(38);
    m_captureBtn->setFont(uiFont(13.5, 700));
    m_captureBtn->setIconSize(17);
    m_captureBtn->setHorizontalPadding(16);
    m_captureBtn->setToolTip(QStringLiteral("抓取当前画面，自动保存到抓帧相册"));
    connect(m_captureBtn, &QAbstractButton::clicked, this, [this]() { captureFrame(); });
    r2->addWidget(m_captureBtn);
    cv->addLayout(r2);

    // 第三行：循环模式 / 倍速 + 音量 + 全屏
    QHBoxLayout* r3 = new QHBoxLayout;
    r3->setSpacing(4);
    m_btnLoop = new IconButton(Icon::Repeat, 18, ctrl);
    m_btnLoop->setFixedSize(36, 36);
    m_btnLoop->setCheckable(true);
    m_btnLoop->setChecked(true);
    m_btnLoop->setAccentHover(true);
    m_btnLoop->setToolTip(QStringLiteral("循环模式：列表循环"));
    connect(m_btnLoop, &QAbstractButton::clicked, this, [this]() { cycleLoopMode(); });
    r3->addWidget(m_btnLoop);

    m_rateBtn = new PillButton(QStringLiteral("1.0x"), Icon::None, PillStyle::Ghost, ctrl);
    m_rateBtn->setFixedHeight(34);
    m_rateBtn->setFont(uiFont(12.5, 700));
    m_rateBtn->setHorizontalPadding(10);
    m_rateBtn->setToolTip(QStringLiteral("切换播放速度"));
    connect(m_rateBtn, &QAbstractButton::clicked, this, [this]() { cycleRate(); });
    r3->addWidget(m_rateBtn);
    r3->addStretch(1);

    m_btnMute = new IconButton(Icon::Volume, 18, ctrl);
    m_btnMute->setFixedSize(34, 34);
    m_btnMute->setToolTip(QStringLiteral("静音 / 取消静音"));
    connect(m_btnMute, &QAbstractButton::clicked, this, [this]() { toggleMute(); });
    r3->addWidget(m_btnMute);

    m_volSlider = new VolumeSlider(ctrl);
    m_volSlider->setValue(80);
    m_volSlider->onValueChanged = [this](int v) {
        m_engine->setVolume(v);
        if (v > 0 && m_engine->isMuted()) {
            m_engine->setMuted(false);
            m_btnMute->setIcon(Icon::Volume);
        }
    };
    r3->addWidget(m_volSlider);
    r3->addSpacing(2);

    m_btnFullscreen = new IconButton(Icon::Fullscreen, 18, ctrl);
    m_btnFullscreen->setFixedSize(34, 34);
    m_btnFullscreen->setToolTip(QStringLiteral("全屏（F11 / 双击画面）"));
    connect(m_btnFullscreen, &QAbstractButton::clicked, this, [this]() { toggleFullscreen(); });
    r3->addWidget(m_btnFullscreen);
    cv->addLayout(r3);

    left->addWidget(ctrl);
    h->addLayout(left, 1);

    // ---------------- 右列：播放队列 ----------------
    m_queuePanel = new PanelCard(PanelCard::Round, 20, page);
    m_queuePanel->setFixedWidth(302);
    QVBoxLayout* qv = new QVBoxLayout(m_queuePanel);
    qv->setContentsMargins(14, 16, 10, 14);
    qv->setSpacing(6);

    QHBoxLayout* qh = new QHBoxLayout;
    qh->setSpacing(8);
    QLabel* qTitle = makeLabel(QStringLiteral("播放队列"), "queueTitle");
    m_queueCount = makeLabel(QString(), "metaLabel");
    qh->addWidget(qTitle);
    qh->addWidget(m_queueCount);
    qh->addStretch(1);
    qv->addLayout(qh);
    m_queueSource = makeLabel(QString(), "metaLabel");
    qv->addWidget(m_queueSource);
    qv->addSpacing(2);

    m_queueHost = new QWidget;
    m_queueList = new QVBoxLayout(m_queueHost);
    m_queueList->setContentsMargins(0, 0, 6, 0);
    m_queueList->setSpacing(4);
    m_queueList->setAlignment(Qt::AlignTop);
    qv->addWidget(makeScroll(m_queueHost), 1);

    QHBoxLayout* qb = new QHBoxLayout;
    qb->setSpacing(6);
    PillButton* bDel = new PillButton(QStringLiteral("删除"), Icon::Trash, PillStyle::Ghost, m_queuePanel);
    PillButton* bCopy = new PillButton(QStringLiteral("复制"), Icon::Copy, PillStyle::Ghost, m_queuePanel);
    PillButton* bFav = new PillButton(QStringLiteral("收藏"), Icon::Heart, PillStyle::Ghost, m_queuePanel);
    for (PillButton* b : { bDel, bCopy, bFav }) {
        b->setFixedHeight(34);
        b->setFont(uiFont(12, 600));
        b->setIconSize(15);
        b->setHorizontalPadding(8);
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        qb->addWidget(b);
    }
    bDel->setToolTip(QStringLiteral("删除当前影片"));
    bCopy->setToolTip(QStringLiteral("复制当前条目"));
    bFav->setToolTip(QStringLiteral("收藏 / 取消收藏当前影片"));
    connect(bDel, &QAbstractButton::clicked, this, [this]() { if (!m_currentId.isEmpty()) deleteItem(m_currentId); });
    connect(bCopy, &QAbstractButton::clicked, this, [this]() { if (!m_currentId.isEmpty()) duplicateItem(m_currentId); });
    connect(bFav, &QAbstractButton::clicked, this, [this]() { if (!m_currentId.isEmpty()) toggleFavorite(m_currentId); });
    qv->addSpacing(2);
    qv->addLayout(qb);

    h->addWidget(m_queuePanel);
    return page;
}

// ===========================================================================
//  主题与数据刷新
// ===========================================================================
void MainWindow::applyTheme() {
    setStyleSheet(ThemeManager::globalStyleSheet(PAL()));
    if (m_search) m_search->refreshPalette();
    for (ThemeChip* chip : m_themeChips)
        chip->setChecked(chip->themeIndex() == ThemeManager::instance().currentIndex());
    if (m_btnClose) {
        m_btnClose->setCustomColors(PAL().subText, Qt::white, Qt::white);
        m_btnClose->setHoverBg(PAL().danger);
    }
    if (m_btnMin) m_btnMin->setCustomColors(PAL().subText, PAL().text, PAL().text);
    if (m_btnMax) m_btnMax->setCustomColors(PAL().subText, PAL().text, PAL().text);
    if (m_btnFav) m_btnFav->setCustomColors(PAL().subText, PAL().accent, PAL().accent);
    updateTimeLabels(m_engine ? m_engine->position() : 0, m_engine ? m_engine->duration() : 0);
    update();
}

void MainWindow::refreshAll() {
    refreshSidebar();
    updateHero();
    refreshLibrary();
    refreshFavorites();
    refreshGallery();
    refreshPlayerHeader();
    refreshQueue();
}

void MainWindow::refreshSidebar() {
    if (m_navLibrary) m_navLibrary->setBadge(m_lib->allItems().size());
    if (m_navFav) m_navFav->setBadge(m_lib->favoriteCount());
    if (m_navGallery) m_navGallery->setBadge(m_cap->count());
}

void MainWindow::updateHero() {
    const auto& items = m_lib->allItems();
    if (items.isEmpty()) {
        m_hero->setVisible(false);
        return;
    }
    m_hero->setVisible(true);
    const int n = items.size();
    const int idx = ((m_heroIndex % n) + n) % n;
    m_hero->setItem(items.at(idx));
}

void MainWindow::fillGrid(QGridLayout* grid, QWidget* host, const QVector<VideoItem>& items, bool favContext) {
    Q_UNUSED(favContext);
    clearLayout(grid);
    for (int i = 0; i < items.size(); ++i) {
        VideoCard* card = new VideoCard(items.at(i), host);
        card->onPlay = [this](const QString& id) { playById(id, true); };
        card->onToggleFav = [this](const QString& id) { toggleFavorite(id); };
        card->onDuplicate = [this](const QString& id) { duplicateItem(id); };
        card->onDelete = [this](const QString& id) { deleteItem(id); };
        card->onContextMenu = [this](const QString& id, const QPoint& gp) { showItemMenu(id, gp); };
        grid->addWidget(card, i / 3, i % 3);
    }
    // 用占位块补齐最后一行的列宽，避免卡片被拉宽
    const int rem = items.size() % 3;
    if (rem != 0) {
        for (int k = 0; k < 3 - rem; ++k) {
            QWidget* spacer = new QWidget(host);
            spacer->setFixedHeight(8);
            spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            grid->addWidget(spacer, items.size() / 3, rem + k);
        }
    }
}

void MainWindow::refreshLibrary() {
    const QString kw = m_search ? m_search->text().trimmed() : QString();
    const QVector<VideoItem> items = m_lib->query(kw, static_cast<SortMode>(m_sortMode), false);

    if (kw.isEmpty()) {
        m_libStats->setText(QStringLiteral("共 %1 部 · 总时长 %2 · 占用 %3")
                                .arg(m_lib->allItems().size())
                                .arg(VideoItem::prettyDuration(m_lib->totalDurationMs()))
                                .arg(VideoItem::prettySize(m_lib->totalSize())));
    } else {
        m_libStats->setText(QStringLiteral("搜索「%1」 · 找到 %2 部").arg(kw).arg(items.size()));
    }

    fillGrid(m_libGrid, m_libGridHost, items, false);

    clearLayout(m_libList);
    for (int i = 0; i < items.size(); ++i) {
        VideoRow* row = new VideoRow(items.at(i), i, m_libListHost);
        row->onPlay = [this](const QString& id) { playById(id, true); };
        row->onToggleFav = [this](const QString& id) { toggleFavorite(id); };
        row->onDuplicate = [this](const QString& id) { duplicateItem(id); };
        row->onDelete = [this](const QString& id) { deleteItem(id); };
        row->onContextMenu = [this](const QString& id, const QPoint& gp) { showItemMenu(id, gp); };
        m_libList->addWidget(row);
    }

    const bool empty = items.isEmpty();
    EmptyState* es = static_cast<EmptyState*>(m_libEmpty);
    if (empty) {
        if (m_lib->allItems().isEmpty()) {
            es->setContent(QStringLiteral("媒体库还是空的"),
                           QStringLiteral("点击左侧「导入视频」，或直接把视频文件拖进窗口，开启你的私人影院"));
            es->setButtonText(QStringLiteral("导入视频"));
            es->onAction = [this]() { importVideos(); };
        } else {
            es->setContent(QStringLiteral("没有找到相关影片"), QStringLiteral("换个关键词试试，或者清空搜索框查看全部影片"));
            es->setButtonText(QStringLiteral("清空搜索"));
            es->onAction = [this]() { if (m_search) m_search->clear(); };
        }
    }
    m_libEmpty->setVisible(empty);
    m_libGridHost->setVisible(!empty && !m_listView);
    m_libListHost->setVisible(!empty && m_listView);
    if (m_viewGridBtn) m_viewGridBtn->setChecked(!m_listView);
    if (m_viewListBtn) m_viewListBtn->setChecked(m_listView);
}

void MainWindow::refreshFavorites() {
    const QString kw = m_search ? m_search->text().trimmed() : QString();
    QVector<VideoItem> items;
    qint64 total = 0;
    for (const VideoItem& v : m_lib->favoriteItems()) {
        if (kw.isEmpty() || v.title.contains(kw, Qt::CaseInsensitive) || v.tags.contains(kw, Qt::CaseInsensitive)) {
            items.append(v);
            total += v.durationMs;
        }
    }
    m_favStats->setText(QStringLiteral("共 %1 部收藏 · 合计 %2").arg(items.size()).arg(VideoItem::prettyDuration(total)));
    fillGrid(m_favGrid, m_favGridHost, items, true);

    const bool empty = items.isEmpty();
    EmptyState* es = static_cast<EmptyState*>(m_favEmpty);
    if (empty) {
        if (kw.isEmpty()) {
            es->setContent(QStringLiteral("还没有收藏任何影片"),
                           QStringLiteral("看到喜欢的影片，点一下封面右上角的 ♥ 把它留在这里"));
            es->setButtonText(QStringLiteral("去媒体库逛逛"));
            es->onAction = [this]() { goPage(PageLibrary); };
        } else {
            es->setContent(QStringLiteral("收藏里没有找到「%1」").arg(kw), QStringLiteral("换个关键词试试，或清空搜索框查看全部收藏"));
            es->setButtonText(QStringLiteral("清空搜索"));
            es->onAction = [this]() { if (m_search) m_search->clear(); };
        }
    }
    m_favEmpty->setVisible(empty);
    m_favGridHost->setVisible(!empty);
}

void MainWindow::refreshGallery() {
    const auto& snaps = m_cap->items();
    m_galStats->setText(QStringLiteral("共 %1 张抓帧 · 占用 %2").arg(snaps.size()).arg(VideoItem::prettySize(m_cap->totalBytes())));

    clearLayout(m_galGrid);
    for (int i = 0; i < snaps.size(); ++i) {
        SnapshotCard* card = new SnapshotCard(snaps.at(i), i, m_galGridHost);
        card->onOpen = [this](const QString& path) { openSnapshot(path); };
        card->onDelete = [this](int index) { deleteSnapshot(index); };
        card->onContextMenu = [this](int index, const QPoint& gp) { showSnapshotMenu(index, gp); };
        m_galGrid->addWidget(card, i / 3, i % 3);
    }
    const int total = snaps.size();
    const int rem = total % 3;
    if (rem != 0) {
        for (int k = 0; k < 3 - rem; ++k) {
            QWidget* spacer = new QWidget(m_galGridHost);
            spacer->setFixedHeight(8);
            spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            m_galGrid->addWidget(spacer, total / 3, rem + k);
        }
    }
    const bool empty = total == 0;
    m_galEmpty->setVisible(empty);
    m_galGridHost->setVisible(!empty);
}

void MainWindow::refreshPlayerHeader() {
    const VideoItem* it = m_lib->item(m_currentId);
    if (!it) {
        m_playerTitle->setText(QStringLiteral("还没有正在播放的影片"));
        m_playerMeta->setText(QStringLiteral("从媒体库或收藏里挑一部，开启今日放映"));
        m_btnFav->setIcon(Icon::Heart);
        m_btnFav->setChecked(false);
        return;
    }
    const int avail = qMax(180, m_playerTitle->width() > 0 ? m_playerTitle->width() : 520);
    m_playerTitle->setText(QFontMetrics(uiFont(18, 800)).elidedText(it->title, Qt::ElideRight, avail));
    QString meta = it->tags.isEmpty() ? it->formatText() : (it->tags + QStringLiteral(" · ") + it->formatText());
    meta += QStringLiteral(" · %1 · %2 · %3").arg(it->resolutionText(), it->sizeText(), it->durationText());
    if (it->playCount > 0) meta += QStringLiteral(" · 已看 %1 次").arg(it->playCount);
    m_playerMeta->setText(meta);
    m_btnFav->setIcon(it->favorite ? Icon::HeartFilled : Icon::Heart);
    m_btnFav->setChecked(it->favorite);
    m_btnFav->setToolTip(it->favorite ? QStringLiteral("取消收藏") : QStringLiteral("收藏"));
}

void MainWindow::refreshQueue() {
    // 过滤已不在媒体库中的条目
    for (int i = m_queueOrder.size() - 1; i >= 0; --i) {
        if (!m_lib->item(m_queueOrder.at(i))) m_queueOrder.removeAt(i);
    }
    clearLayout(m_queueList);
    m_queueRows.clear();
    for (int i = 0; i < m_queueOrder.size(); ++i) {
        const VideoItem* it = m_lib->item(m_queueOrder.at(i));
        if (!it) continue;
        QueueRow* row = new QueueRow(*it, i, m_queueOrder.at(i) == m_currentId, m_queueHost);
        row->onClick = [this](const QString& id) { startPlayback(id); };
        row->onContextMenu = [this](const QString& id, const QPoint& gp) { showItemMenu(id, gp); };
        m_queueList->addWidget(row);
        m_queueRows.append(row);
    }
    m_queueHost->setFixedHeight(qMax(1, m_queueOrder.size()) * 62 + 4);
    m_queueCount->setText(QStringLiteral("%1 部").arg(m_queueOrder.size()));
    m_queueSource->setText(QStringLiteral("队列来源 · %1").arg(m_queueFromFav ? QStringLiteral("我的收藏") : QStringLiteral("媒体库")));
}

void MainWindow::updateTimeLabels(qint64 pos, qint64 dur) {
    if (!m_timeLabel || !m_timeInfoLabel) return;
    if (dur < 0) dur = 0;
    if (pos < 0) pos = 0;
    if (dur > 0 && pos > dur) pos = dur;
    const QString cur = VideoItem::prettyDuration(pos);
    const QString tot = VideoItem::prettyDuration(dur);
    const QString rem = VideoItem::prettyDuration(qMax<qint64>(0, dur - pos));
    m_timeLabel->setText(QStringLiteral("<span style='font-size:15px;font-weight:800;color:%1;'>%2</span>"
                                        "<span style='color:%3;font-size:12px;'> / %4</span>")
                             .arg(PAL().accent.name(), cur, PAL().subText.name(), tot));
    m_timeInfoLabel->setText(QStringLiteral("已播放 %1 · 总时长 %2 · 剩余 %3").arg(cur, tot, rem));
}

// ===========================================================================
//  导航
// ===========================================================================
void MainWindow::goPage(Page p) {
    if (!m_stack) return;
    m_stack->setCurrentIndex(int(p));
    if (p == PagePlayer) {
        if (m_navFav) m_navFav->setChecked(m_queueFromFav && m_navFav->isChecked());
    }
    if (m_navLibrary) m_navLibrary->setChecked(p == PageLibrary || (p == PagePlayer && !m_queueFromFav));
    if (m_navFav) m_navFav->setChecked(p == PageFavorites || (p == PagePlayer && m_queueFromFav));
    if (m_navGallery) m_navGallery->setChecked(p == PageGallery);
    if (p == PagePlayer) refreshPlayerHeader();
}

void MainWindow::onSearchChanged(const QString&) {
    refreshLibrary();
    refreshFavorites();
}

void MainWindow::cycleSort() {
    static const QString names[] = { QStringLiteral("最近添加"), QStringLiteral("名称 A-Z"),
                                     QStringLiteral("时长最长"), QStringLiteral("文件最大") };
    m_sortMode = (m_sortMode + 1) % 4;
    m_sortBtn->setText(QStringLiteral("排序 · %1").arg(names[m_sortMode]));
    refreshLibrary();
}

void MainWindow::setListView(bool listView) {
    m_listView = listView;
    refreshLibrary();
}

void MainWindow::cycleTheme() {
    const int n = ThemeManager::instance().themes().size();
    ThemeManager::instance().setTheme((ThemeManager::instance().currentIndex() + 1) % n);
    showToast(QStringLiteral("已切换主题 · %1").arg(PAL().name));
}

// ===========================================================================
//  播放控制
// ===========================================================================
void MainWindow::wireEngine() {
    m_engine->onFrame = [this](const QImage& img) { onFrame(img); };
    m_engine->onProgress = [this](qint64 p, qint64 d) { onProgress(p, d); };
    m_engine->onDurationChanged = [this](qint64 d) { onDurationChanged(d); };
    m_engine->onPlayingChanged = [this](bool p) { onPlayingChanged(p); };
    m_engine->onEnded = [this]() { onEnded(); };
    m_engine->onError = [this](const QString& msg) { onEngineError(msg); };
}

void MainWindow::buildQueueFor(const QString& fromId) {
    QVector<VideoItem> src;
    if (m_stack->currentWidget() == m_pageFav) {
        m_queueFromFav = true;
        src = m_lib->favoriteItems();
    } else {
        m_queueFromFav = false;
        const QString kw = m_search ? m_search->text().trimmed() : QString();
        src = m_lib->query(kw, static_cast<SortMode>(m_sortMode), false);
        if (src.isEmpty()) src = m_lib->allItems();
    }
    m_queueOrder.clear();
    for (const VideoItem& v : src) m_queueOrder.append(v.id);
    if (!m_queueOrder.contains(fromId)) m_queueOrder.append(fromId);
}

void MainWindow::playById(const QString& id, bool rebuildQueue) {
    if (id.isEmpty()) return;
    if (rebuildQueue) buildQueueFor(id);
    startPlayback(id);
}

void MainWindow::startPlayback(const QString& id) {
    const VideoItem* it = m_lib->item(id);
    if (!it) return;
    if (!QFileInfo::exists(it->filePath)) {
        showToast(QStringLiteral("找不到视频文件：%1").arg(QFileInfo(it->filePath).fileName()), true);
        return;
    }
    m_currentId = id;
    if (!m_queueOrder.contains(id)) m_queueOrder.append(id);

    m_canvas->setError(QString());
    m_canvas->clearFrame();
    m_canvas->setPlaying(false);
    m_canvas->setLoading(true);
    m_timeline->setRange(0);
    m_timeline->setValue(0);
    m_btnPlay->setPlaying(false);
    updateTimeLabels(0, 0);

    m_lib->touchPlayed(id);
    m_engine->playFile(it->filePath);

    goPage(PagePlayer);
    refreshPlayerHeader();
    refreshQueue();
}

void MainWindow::togglePlayPause() {
    if (m_currentId.isEmpty()) {
        const auto& items = m_lib->allItems();
        if (items.isEmpty()) {
            showToast(QStringLiteral("媒体库里还没有影片，先导入一部吧"));
            return;
        }
        playById(items.first().id, true);
        return;
    }
    m_engine->togglePlayPause();
}

void MainWindow::playNext(bool autoAdvance) {
    if (m_queueOrder.isEmpty()) return;
    const int idx = m_queueOrder.indexOf(m_currentId);
    const LoopMode mode = m_engine->loopMode();
    if (mode == LoopMode::Shuffle) {
        if (m_queueOrder.size() <= 1) { startPlayback(m_queueOrder.first()); return; }
        int r = idx;
        while (r == idx) r = QRandomGenerator::global()->bounded(m_queueOrder.size());
        startPlayback(m_queueOrder.at(r));
        return;
    }
    int next = idx + 1;
    if (next >= m_queueOrder.size()) {
        if (mode == LoopMode::Sequential) {
            if (autoAdvance) {
                m_canvas->setPlaying(false);
                m_btnPlay->setPlaying(false);
                showToast(QStringLiteral("队列已播完，点击播放可重新开始"));
            }
            return;
        }
        next = 0;
    }
    startPlayback(m_queueOrder.at(next));
}

void MainWindow::playPrev() {
    if (m_queueOrder.isEmpty()) return;
    const int idx = m_queueOrder.indexOf(m_currentId);
    const int prev = idx <= 0 ? m_queueOrder.size() - 1 : idx - 1;
    startPlayback(m_queueOrder.at(prev));
}

void MainWindow::reloadCurrent() {
    if (m_currentId.isEmpty()) return;
    const VideoItem* it = m_lib->item(m_currentId);
    m_canvas->setError(QString());
    m_canvas->clearFrame();
    m_canvas->setPlaying(false);
    m_canvas->setLoading(true);
    m_timeline->setValue(0);
    updateTimeLabels(0, m_engine->duration());
    m_engine->reload();
    showToast(QStringLiteral("已重新加载《%1》").arg(it ? it->title : QString()));
}

void MainWindow::skipBy(qint64 deltaMs) {
    if (m_currentId.isEmpty()) return;
    const qint64 dur = m_engine->duration();
    const qint64 target = qBound<qint64>(0, m_engine->position() + deltaMs, qMax<qint64>(0, dur));
    m_engine->seek(target);
    m_timeline->setValue(target);
    updateTimeLabels(target, dur);
}

void MainWindow::stepVolume(int delta) {
    const int v = qBound(0, m_engine->volume() + delta, 100);
    m_engine->setVolume(v);
    m_volSlider->setValue(v);
    if (v > 0 && m_engine->isMuted()) {
        m_engine->setMuted(false);
        m_btnMute->setIcon(Icon::Volume);
    }
    showToast(QStringLiteral("音量 %1%").arg(v));
}

void MainWindow::toggleMute() {
    const bool now = !m_engine->isMuted();
    m_engine->setMuted(now);
    m_btnMute->setIcon(now ? Icon::VolumeMute : Icon::Volume);
    showToast(now ? QStringLiteral("已静音") : QStringLiteral("已取消静音"));
}

void MainWindow::cycleRate() {
    static const double rates[] = { 1.0, 1.25, 1.5, 2.0, 0.75, 0.5 };
    static const int n = 6;
    int cur = 0;
    for (int i = 0; i < n; ++i) if (qAbs(rates[i] - m_engine->rate()) < 0.001) cur = i;
    const double next = rates[(cur + 1) % n];
    m_engine->setRate(next);
    const QString txt = QString::number(next, 'f', (next == 0.75 || next == 1.25) ? 2 : 1) + "x";
    m_rateBtn->setText(txt);
    m_rateBtn->adjustSize();
    showToast(QStringLiteral("播放速度 %1").arg(txt));
}

void MainWindow::cycleLoopMode() {
    const LoopMode cur = m_engine->loopMode();
    LoopMode next;
    QString name;
    switch (cur) {
    case LoopMode::ListLoop: next = LoopMode::SingleLoop; name = QStringLiteral("单曲循环"); break;
    case LoopMode::SingleLoop: next = LoopMode::Shuffle; name = QStringLiteral("随机播放"); break;
    case LoopMode::Shuffle: next = LoopMode::Sequential; name = QStringLiteral("顺序播放"); break;
    default: next = LoopMode::ListLoop; name = QStringLiteral("列表循环"); break;
    }
    m_engine->setLoopMode(next);
    Icon ic = Icon::Repeat;
    if (next == LoopMode::SingleLoop) ic = Icon::RepeatOne;
    else if (next == LoopMode::Shuffle) ic = Icon::Shuffle;
    else if (next == LoopMode::Sequential) ic = Icon::List;
    m_btnLoop->setIcon(ic);
    m_btnLoop->setChecked(next != LoopMode::Sequential);
    m_btnLoop->setToolTip(QStringLiteral("循环模式：%1").arg(name));
    showToast(QStringLiteral("循环模式 · %1").arg(name));
}

void MainWindow::toggleFullscreen() {
    if (!m_isFullscreen) {
        if (!isOnPlayerPage()) goPage(PagePlayer);
        m_isFullscreen = true;
        m_wasMaximized = isMaximized();
        m_sideBar->hide();
        m_titleBar->hide();
        m_queuePanel->hide();
        if (m_wasMaximized) showNormal();
        showFullScreen();
        m_btnFullscreen->setIcon(Icon::ExitFullscreen);
        if (m_grip) m_grip->hide();
    } else {
        m_isFullscreen = false;
        m_sideBar->show();
        m_titleBar->show();
        m_queuePanel->show();
        if (m_wasMaximized) showMaximized(); else showNormal();
        m_btnFullscreen->setIcon(Icon::Fullscreen);
        if (m_grip) m_grip->show();
    }
}

void MainWindow::onEnded() { playNext(true); }

void MainWindow::onFrame(const QImage& img) {
    if (m_canvas) m_canvas->setFrame(img);
}

void MainWindow::onProgress(qint64 pos, qint64 dur) {
    if (!m_scrubbing) m_timeline->setValue(pos);
    updateTimeLabels(pos, dur);
}

void MainWindow::onDurationChanged(qint64 dur) {
    m_timeline->setRange(dur);
    updateTimeLabels(m_engine->position(), dur);
    if (!m_currentId.isEmpty() && dur > 0) m_lib->updateDuration(m_currentId, dur);
}

void MainWindow::onPlayingChanged(bool playing) {
    m_canvas->setPlaying(playing);
    m_btnPlay->setPlaying(playing);
    if (playing) m_canvas->setLoading(false);
}

void MainWindow::onEngineError(const QString& msg) {
    m_canvas->setLoading(false);
    m_canvas->setPlaying(false);
    m_btnPlay->setPlaying(false);
    showToast(msg, true);
    if (!m_canvas->hasFrame()) m_canvas->setError(msg);
}

// ===========================================================================
//  影片 / 相册操作
// ===========================================================================
void MainWindow::toggleFavorite(const QString& id) {
    if (id.isEmpty()) return;
    m_lib->toggleFavorite(id);   // 触发 onLibraryChanged → refreshAll
}

void MainWindow::duplicateItem(const QString& id) {
    if (id.isEmpty()) return;
    m_lib->duplicate(id);
}

void MainWindow::deleteItem(const QString& id) {
    const VideoItem* it = m_lib->item(id);
    if (!it) return;
    const QString title = it->title;
    const bool ok = ConfirmDialog::ask(this, QStringLiteral("删除这部影片？"),
                                       QStringLiteral("确定要把《%1》从片库中移除吗？\n视频文件本身不会被删除，之后仍然可以重新导入。").arg(title),
                                       QStringLiteral("删除"), true);
    if (!ok) return;

    if (id == m_currentId) {
        m_engine->stop();
        m_currentId.clear();
        m_canvas->clearFrame();
        m_canvas->setPlaying(false);
        m_btnPlay->setPlaying(false);
        m_timeline->setRange(0);
        m_timeline->setValue(0);
        updateTimeLabels(0, 0);
    }
    m_queueOrder.removeAll(id);
    m_lib->remove(id);    // 触发 refreshAll

    if (m_currentId.isEmpty() && isOnPlayerPage()) goPage(PageLibrary);
}

void MainWindow::copyItemPath(const QString& id) {
    const VideoItem* it = m_lib->item(id);
    if (!it) return;
    if (QClipboard* cb = QApplication::clipboard()) cb->setText(it->filePath);
    showToast(QStringLiteral("已复制《%1》的文件路径").arg(it->title));
}

void MainWindow::captureFrame() {
    if (m_currentId.isEmpty()) {
        showToast(QStringLiteral("先播放一部影片再抓帧吧"), true);
        return;
    }
    const QImage frame = m_canvas->currentFrame();
    if (frame.isNull()) {
        showToast(QStringLiteral("画面还在路上，稍等片刻再抓帧"), true);
        return;
    }
    const VideoItem* it = m_lib->item(m_currentId);
    const double fps = m_engine->fpsGuess();
    const qint64 pos = m_engine->position();
    const qint64 frameNo = qint64(qRound(pos / 1000.0 * fps));
    const SnapshotInfo info = m_cap->capture(frame, it ? it->title : QString(), it ? it->filePath : QString(), frameNo, pos, fps);
    if (info.imagePath.isEmpty()) {
        showToast(QStringLiteral("抓帧保存失败"), true);
        return;
    }
    showToast(QStringLiteral("已抓取第 %1 帧 · %2 · %3，已存入 snapshots/").arg(frameNo).arg(info.resolutionText(), info.sizeText()));
}

void MainWindow::openSnapshot(const QString& path) {
    if (path.isEmpty()) return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void MainWindow::deleteSnapshot(int index) {
    const SnapshotInfo s = m_cap->items().value(index);
    if (s.imagePath.isEmpty()) return;
    const bool ok = ConfirmDialog::ask(this, QStringLiteral("删除这张抓帧？"),
                                       QStringLiteral("将同时删除图片文件：\n%1").arg(QFileInfo(s.imagePath).fileName()),
                                       QStringLiteral("删除"), true);
    if (!ok) return;
    m_cap->removeAt(index);
    showToast(QStringLiteral("已删除抓帧"));
}

void MainWindow::showItemMenu(const QString& id, const QPoint& pos) {
    const VideoItem* it = m_lib->item(id);
    if (!it) return;

    QMenu* menu = createMenu(this);
    QAction* aPlay = addMenuAction(menu, Icon::Play, QStringLiteral("播放"));
    QAction* aFav = addMenuAction(menu, it->favorite ? Icon::HeartFilled : Icon::Heart,
                                  it->favorite ? QStringLiteral("取消收藏") : QStringLiteral("收藏"), PAL().accent);
    QAction* aReload = addMenuAction(menu, Icon::Reload, QStringLiteral("重新加载"));
    menu->addSeparator();
    QAction* aCopyEntry = addMenuAction(menu, Icon::Copy, QStringLiteral("复制条目（生成副本）"));
    QAction* aCopyPath = addMenuAction(menu, Icon::Folder, QStringLiteral("复制文件路径"));
    menu->addSeparator();
    QAction* aDel = addMenuAction(menu, Icon::Trash, QStringLiteral("删除"), PAL().danger);

    QAction* chosen = menu->exec(pos);
    menu->deleteLater();
    if (!chosen) return;

    if (chosen == aPlay) {
        if (isOnPlayerPage()) startPlayback(id);
        else playById(id, true);
    } else if (chosen == aFav) {
        toggleFavorite(id);
    } else if (chosen == aReload) {
        if (id == m_currentId) reloadCurrent();
        else { playById(id, true); }
    } else if (chosen == aCopyEntry) {
        duplicateItem(id);
    } else if (chosen == aCopyPath) {
        copyItemPath(id);
    } else if (chosen == aDel) {
        deleteItem(id);
    }
}

void MainWindow::showSnapshotMenu(int index, const QPoint& pos) {
    const SnapshotInfo s = m_cap->items().value(index);
    if (s.imagePath.isEmpty()) return;

    QMenu* menu = createMenu(this);
    QAction* aOpen = addMenuAction(menu, Icon::Image, QStringLiteral("查看大图"));
    QAction* aFolder = addMenuAction(menu, Icon::Folder, QStringLiteral("打开所在文件夹"));
    QAction* aCopy = addMenuAction(menu, Icon::Copy, QStringLiteral("复制图片路径"));
    menu->addSeparator();
    QAction* aDel = addMenuAction(menu, Icon::Trash, QStringLiteral("删除"), PAL().danger);

    QAction* chosen = menu->exec(pos);
    menu->deleteLater();
    if (!chosen) return;
    if (chosen == aOpen) {
        openSnapshot(s.imagePath);
    } else if (chosen == aFolder) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(s.imagePath).absolutePath()));
    } else if (chosen == aCopy) {
        if (QClipboard* cb = QApplication::clipboard()) cb->setText(s.imagePath);
        showToast(QStringLiteral("已复制图片路径"));
    } else if (chosen == aDel) {
        deleteSnapshot(index);
    }
}

void MainWindow::importVideos() {
    const QString startDir = QFileInfo(AppPaths::videosDir()).exists()
                                 ? AppPaths::videosDir()
                                 : QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("导入视频"),
        startDir,
        QStringLiteral("视频文件 (*.mp4 *.m4v *.mov *.avi *.mkv *.wmv *.flv *.webm *.mpg *.mpeg *.ts);;所有文件 (*.*)"));
    if (files.isEmpty()) return;
    m_lib->importPaths(files);
    if (m_lib->isImporting()) {
        m_toast->showSticky(QStringLiteral("正在读取影片信息…"));
    }
}

void MainWindow::showToast(const QString& text, bool error) {
    if (m_toast) m_toast->showMessage(text, error);
}

void MainWindow::toggleMaximize() {
    if (isMaximized()) showNormal();
    else showMaximized();
    if (m_btnMax) m_btnMax->setToolTip(isMaximized() ? QStringLiteral("还原") : QStringLiteral("最大化"));
}

// ===========================================================================
//  窗口事件
// ===========================================================================
void MainWindow::paintEvent(QPaintEvent*) {
    QPainter p(this);
    QLinearGradient g(0, 0, width(), height());
    g.setColorAt(0.0, PAL().bg);
    g.setColorAt(1.0, PAL().bg2);
    p.fillRect(rect(), g);
    // 右上角氛围光
    QRadialGradient rg(width() - 100, -60, 520);
    rg.setColorAt(0.0, ThemeManager::withAlpha(PAL().accent, 48));
    rg.setColorAt(0.6, ThemeManager::withAlpha(PAL().accent2, 16));
    rg.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(rect(), rg);
}

void MainWindow::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    if (m_grip) m_grip->move(width() - 18, height() - 18);
    if (m_toast) m_toast->reposition();
    if (isOnPlayerPage()) refreshPlayerHeader();
}

void MainWindow::keyPressEvent(QKeyEvent* e) {
    switch (e->key()) {
    case Qt::Key_Escape:
        if (m_isFullscreen) { toggleFullscreen(); return; }
        break;
    case Qt::Key_F11:
        toggleFullscreen();
        return;
    case Qt::Key_Space:
        togglePlayPause();
        return;
    case Qt::Key_Left:
        skipBy(-5000);
        return;
    case Qt::Key_Right:
        skipBy(5000);
        return;
    case Qt::Key_Up:
        stepVolume(5);
        return;
    case Qt::Key_Down:
        stepVolume(-5);
        return;
    case Qt::Key_M:
        toggleMute();
        return;
    default:
        break;
    }
    QWidget::keyPressEvent(e);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
    if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* e) {
    QStringList files;
    for (const QUrl& url : e->mimeData()->urls()) {
        if (url.isLocalFile()) files << url.toLocalFile();
    }
    if (!files.isEmpty()) {
        m_lib->importPaths(files);
        if (m_lib->isImporting()) m_toast->showSticky(QStringLiteral("正在读取影片信息…"));
    }
}

void MainWindow::closeEvent(QCloseEvent* e) {
    m_lib->saveAll();
    m_cap->save();
    QWidget::closeEvent(e);
}

bool MainWindow::eventFilter(QObject* obj, QEvent* e) {
    if (obj == m_titleBar) {
        if (e->type() == QEvent::MouseButtonPress) {
            QMouseEvent* me = static_cast<QMouseEvent*>(e);
            if (me->button() == Qt::LeftButton) {
                if (isMaximized()) {
                    toggleMaximize();
                    m_dragOffset = QPoint(width() / 2, 36);
                } else {
                    m_dragOffset = me->globalPosition().toPoint() - frameGeometry().topLeft();
                }
                m_dragging = true;
                return true;
            }
        } else if (e->type() == QEvent::MouseMove && m_dragging) {
            QMouseEvent* me = static_cast<QMouseEvent*>(e);
            if (me->buttons() & Qt::LeftButton) {
                move(me->globalPosition().toPoint() - m_dragOffset);
                return true;
            }
        } else if (e->type() == QEvent::MouseButtonRelease) {
            m_dragging = false;
        } else if (e->type() == QEvent::MouseButtonDblClick) {
            toggleMaximize();
            return true;
        }
    }
    return QWidget::eventFilter(obj, e);
}
