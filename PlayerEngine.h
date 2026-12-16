#pragma once
// ============================================================================
//  PlayerEngine.h —— 播放引擎：封装 QMediaPlayer / QAudioOutput / QVideoSink
//  对外只暴露与界面无关的播放语义，界面层通过 std::function 回调接收事件
// ============================================================================
#include <QObject>
#include <QImage>
#include <QString>
#include <functional>

class QMediaPlayer;
class QAudioOutput;
class QVideoSink;

// 循环模式：顺序 / 列表循环 / 单曲循环 / 随机
enum class LoopMode { Sequential, ListLoop, SingleLoop, Shuffle };

class PlayerEngine : public QObject {
public:
    explicit PlayerEngine(QObject* parent = nullptr);

    // ---- 传输控制 ----
    void playFile(const QString& path);   // 载入并播放
    void togglePlayPause();
    void pause();
    void resume();
    void reload();                        // 重新加载当前视频（从头开始）
    void stop();
    void seek(qint64 ms);

    // ---- 声音与速度 ----
    void setVolume(int percent);
    void setMuted(bool muted);
    void setRate(double rate);
    void setLoopMode(LoopMode mode);

    // ---- 状态查询 ----
    bool isPlaying() const;
    bool hasSource() const { return !m_currentPath.isEmpty(); }
    qint64 position() const;
    qint64 duration() const;
    int volume() const { return m_volume; }
    bool isMuted() const { return m_muted; }
    double rate() const { return m_rate; }
    LoopMode loopMode() const { return m_loop; }
    QString currentPath() const { return m_currentPath; }
    double fpsGuess() const;              // 用于「帧号」换算的帧率估计
    int decodedFrames() const { return m_frames; }

    // ---- 事件回调（由界面层装配）----
    std::function<void(bool playing)> onPlayingChanged;
    std::function<void(qint64 pos, qint64 dur)> onProgress;
    std::function<void(qint64 dur)> onDurationChanged;
    std::function<void()> onMediaReady;
    std::function<void()> onEnded;        // 自然播完（单曲循环时引擎内部消化，不触发）
    std::function<void(const QString& msg)> onError;
    std::function<void(const QImage& frame)> onFrame;

private:
    void resetMeasure();

    QMediaPlayer* m_player = nullptr;
    QAudioOutput* m_audio = nullptr;
    QVideoSink* m_sink = nullptr;

    LoopMode m_loop = LoopMode::ListLoop;
    QString m_currentPath;
    double m_rate = 1.0;
    int m_volume = 80;
    bool m_muted = false;
    bool m_inSingleLoop = false;
    bool m_lastPlaying = false;   // 上一次通知给界面的播放状态（去重用）

    double m_metaFps = 0.0;
    double m_measuredFps = 0.0;
    int m_frames = 0;
    qint64 m_measureStartPos = -1;
    int m_measureFrames = 0;
};
