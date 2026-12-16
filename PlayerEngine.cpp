#include "PlayerEngine.h"

#include <QAudioOutput>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoSink>
#include <QtMath>

PlayerEngine::PlayerEngine(QObject* parent) : QObject(parent) {
    m_player = new QMediaPlayer(this);
    m_audio = new QAudioOutput(this);
    m_sink = new QVideoSink(this);

    m_audio->setVolume(m_volume / 100.0);
    m_player->setAudioOutput(m_audio);
    m_player->setVideoSink(m_sink);
    m_player->setPlaybackRate(m_rate);

    // ---- 解码帧 → 图像 ----
    connect(m_sink, &QVideoSink::videoFrameChanged, this, [this](const QVideoFrame& frame) {
        if (!frame.isValid()) return;
        ++m_frames;

        // 以 1 秒为窗口估算实际帧率，作为「帧号」换算的兜底
        const qint64 pos = m_player->position();
        if (m_measureStartPos < 0) { m_measureStartPos = pos; m_measureFrames = 0; }
        ++m_measureFrames;
        const qint64 span = pos - m_measureStartPos;
        if (span >= 1000) {
            const double fps = m_measureFrames * 1000.0 / double(span);
            if (fps > 10.0 && fps < 70.0) m_measuredFps = fps;
            m_measureStartPos = pos;
            m_measureFrames = 0;
        }

        const QImage img = frame.toImage();
        if (!img.isNull() && onFrame) onFrame(img);
    });

    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState st) {
        // 以播放状态机为准推导「正在播放」：Playing 即播放中，Paused/Stopped 即停止
        const bool playing = (st == QMediaPlayer::PlayingState);
        if (playing == m_lastPlaying) return;
        m_lastPlaying = playing;
        if (onPlayingChanged) onPlayingChanged(playing);
    });

    connect(m_player, &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
        if (!m_inSingleLoop && onProgress) onProgress(pos, m_player->duration());
    });

    connect(m_player, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
        if (onDurationChanged) onDurationChanged(dur);
    });

    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus st) {
        if (st == QMediaPlayer::LoadingMedia) {
            resetMeasure();
        } else if (st == QMediaPlayer::LoadedMedia) {
            const QVariant rate = m_player->metaData().value(QMediaMetaData::VideoFrameRate);
            const double fps = rate.toDouble();
            m_metaFps = (fps > 10.0 && fps < 70.0) ? fps : 0.0;
            if (onMediaReady) onMediaReady();
        } else if (st == QMediaPlayer::EndOfMedia) {
            if (m_loop == LoopMode::SingleLoop) {
                // 单曲循环：引擎内部消化，不惊动外层队列
                m_inSingleLoop = true;
                m_player->setPosition(0);
                m_player->play();
                m_inSingleLoop = false;
            } else if (onEnded) {
                onEnded();
            }
        } else if (st == QMediaPlayer::InvalidMedia) {
            if (onError) onError(QStringLiteral("无法打开该视频，文件可能已损坏或格式不受支持"));
        }
    });

    connect(m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error err, const QString& str) {
        if (err == QMediaPlayer::NoError) return;
        if (err == QMediaPlayer::ResourceError && m_currentPath.isEmpty()) return;
        if (onError) onError(str.isEmpty() ? QStringLiteral("播放出现异常") : str);
    });
}

void PlayerEngine::resetMeasure() {
    m_frames = 0;
    m_measureStartPos = -1;
    m_measureFrames = 0;
    m_measuredFps = 0.0;
    m_metaFps = 0.0;
}

void PlayerEngine::playFile(const QString& path) {
    m_currentPath = path;
    resetMeasure();
    m_player->stop();
    m_player->setSource(QUrl());               // 先释放旧片源，避免残留画面
    m_player->setSource(QUrl::fromLocalFile(path));
    m_player->setPlaybackRate(m_rate);
    m_player->play();
}

void PlayerEngine::togglePlayPause() {
    if (m_currentPath.isEmpty()) return;
    if (m_player->isPlaying()) m_player->pause();
    else m_player->play();
}

void PlayerEngine::pause() { if (m_player->isPlaying()) m_player->pause(); }
void PlayerEngine::resume() { if (!m_currentPath.isEmpty() && !m_player->isPlaying()) m_player->play(); }
void PlayerEngine::stop() { m_player->stop(); }

void PlayerEngine::reload() {
    if (m_currentPath.isEmpty()) return;
    const QString path = m_currentPath;
    resetMeasure();
    m_player->stop();
    m_player->setSource(QUrl());
    m_player->setSource(QUrl::fromLocalFile(path));
    m_player->setPlaybackRate(m_rate);
    m_player->play();
}

void PlayerEngine::seek(qint64 ms) {
    if (m_currentPath.isEmpty()) return;
    const qint64 dur = m_player->duration();
    if (ms < 0) ms = 0;
    if (dur > 0 && ms > dur) ms = dur;
    m_player->setPosition(ms);
}

void PlayerEngine::setVolume(int percent) {
    m_volume = qBound(0, percent, 100);
    m_audio->setVolume(m_volume / 100.0);
}

void PlayerEngine::setMuted(bool muted) {
    m_muted = muted;
    m_audio->setMuted(muted);
}

void PlayerEngine::setRate(double rate) {
    m_rate = qBound(0.5, rate, 2.0);
    m_player->setPlaybackRate(m_rate);
}

void PlayerEngine::setLoopMode(LoopMode mode) { m_loop = mode; }

bool PlayerEngine::isPlaying() const { return m_player->isPlaying(); }
qint64 PlayerEngine::position() const { return m_player->position(); }
qint64 PlayerEngine::duration() const { return m_player->duration(); }

double PlayerEngine::fpsGuess() const {
    if (m_metaFps > 0) return m_metaFps;
    if (m_measuredFps > 0) return m_measuredFps;
    return 25.0;
}
