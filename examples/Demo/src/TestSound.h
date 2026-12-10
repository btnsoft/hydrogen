#pragma once
#include "test.h"

// sounds through miniaudio: a decoded WAV and MP3 for effects, a streamed Ogg Vorbis loop for music
class TestSound: public Test
{
public:
    TestSound()
    {
        addButton("click", "click (wav)");
        addButton("coin", "coin (mp3, random pitch)");
        addButton("music", "music on/off (ogg)");
        addButton("pause", "pause/resume music");
        addButton("pan", "click: left, center, right");

        static const toggle volumes[] = {toggle("music volume 100%", 100), toggle("music volume 50%", 50), toggle("music volume 0%", 0)};
        addToggle("volume", volumes, 3);

        TextStyle st;
        st.font = resources.getResFont("nunito");
        st.fontSize = 24;
        st.color = Color::White;
        st.multiline = true;
        _status = new TextField;
        _status->setStyle(st);
        _status->setPosition(40, 60);
        _status->setSize(600, 300);
        _status->attachTo(_content);

        _bar = new ColorRectSprite;
        _bar->setColor(Color(255, 200, 60));
        _bar->setPosition(40, 260);
        _bar->setSize(0, 12);
        _bar->attachTo(_content);
    }

    ~TestSound()
    {
        sound::stopAll();
    }

    void clicked(string id) override
    {
        if (id == "click")
            resources.getT<ResSound>("click")->play();

        if (id == "coin")
        {
            PlayOptions opt;
            opt.pitch = Random::global().nextFloat(0.8f, 1.25f);
            resources.getT<ResSound>("coin")->play(opt);
        }

        if (id == "music")
        {
            if (_music && !_music->isFinished())
            {
                _music->stop(1000);
                _music = 0;
            }
            else
            {
                PlayOptions opt;
                opt.loop = true;
                opt.fadeIn = 1000;
                opt.group = SOUND_MUSIC;
                _music = resources.getT<ResSound>("music")->play(opt);
            }
        }

        if (id == "pause" && _music)
        {
            if (_music->isPaused())
                _music->resume();
            else
                _music->pause();
        }

        if (id == "pan")
        {
            PlayOptions opt;
            opt.pan = (float)(_pan % 3) - 1.0f;
            _pan++;
            resources.getT<ResSound>("click")->play(opt);
        }
    }

    void toggleClicked(string id, const toggle* data) override
    {
        if (id == "volume")
            sound::setGroupVolume(SOUND_MUSIC, data->value / 100.0f);
    }

    void doUpdate(const UpdateState& us) override
    {
        char str[256];
        float pos = _music ? _music->getPosition() : 0;
        float len = resources.getT<ResSound>("music")->getDuration();
        snprintf(str, sizeof(str), "output: %s\nsounds playing: %d\nmusic: %s %.2f / %.2f s",
                 sound::hasDevice() ? "device" : "silent",
                 sound::getPlayingCount(),
                 !_music || _music->isFinished() ? "stopped" : (_music->isPaused() ? "paused" : "playing"),
                 pos, len);
        _status->setText(str);
        _bar->setWidth(len > 0 ? 560 * pos / len : 0);
    }

private:
    spTextField _status;
    spColorRectSprite _bar;
    spSoundInstance _music;
    int _pan = 0;
};
