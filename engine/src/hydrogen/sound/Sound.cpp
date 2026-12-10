#include "Sound.h"
#include "ResSound.h"
#include "MiniAudio.h"
#include "../core/log.h"
#include <algorithm>
#include <vector>

namespace hydrogen
{
    struct SoundInstance::Voice
    {
        spResSound res;
        ma_sound sound;
        ma_audio_buffer_ref buffer;     // decoded sounds
        ma_decoder decoder;             // streamed sounds
        bool stream = false;
        bool live = false;              // sound and source are initialized
        bool paused = false;
        bool stopping = false;
        float volume = 1, pitch = 1, pan = 0;
    };

    namespace
    {
        bool _ready = false;
        bool _silent = false;           // no device: the mixer is advanced by update()
        bool _device = false;
        ma_engine _engine;
        ma_context _context;
        bool _hasContext = false;
        ma_sound_group _groups[SOUND_GROUPS];
        float _groupVolume[SOUND_GROUPS] = {1, 1};
        float _volume = 1;
        timeMS _lastUpdate = 0;

        // playing, or paused: kept alive here until they finish
        std::vector<spSoundInstance> _active;
        // every instance with a voice, so unloading a sound can stop them
        std::vector<SoundInstance*> _all;

        void kill(SoundInstance::Voice* v)
        {
            if (!v->live)
                return;
            ma_sound_uninit(&v->sound);
            if (v->stream)
                ma_decoder_uninit(&v->decoder);
            else
                ma_audio_buffer_ref_uninit(&v->buffer);
            v->live = false;
            v->paused = false;
        }

        bool finished(const SoundInstance::Voice* v)
        {
            return !v->live || (!v->paused && !ma_sound_is_playing(&v->sound));
        }
    }

    class SoundSystem
    {
    public:
        static spSoundInstance create()
        {
            SoundInstance* s = new SoundInstance;
            _all.push_back(s);
            return s;
        }
    };

    SoundInstance::SoundInstance(): _voice(new Voice)
    {
    }

    SoundInstance::~SoundInstance()
    {
        kill(_voice);
        delete _voice;
        _all.erase(std::remove(_all.begin(), _all.end(), this), _all.end());
    }

    void SoundInstance::stop(timeMS fadeOut)
    {
        if (finished(_voice))
            return;
        if (fadeOut > 0 && !_voice->paused)
        {
            _voice->stopping = true;
            ma_sound_stop_with_fade_in_milliseconds(&_voice->sound, (ma_uint64)fadeOut);
        }
        else
            kill(_voice);
    }

    void SoundInstance::pause()
    {
        if (finished(_voice) || _voice->paused)
            return;
        ma_sound_stop(&_voice->sound);
        _voice->paused = true;
    }

    void SoundInstance::resume()
    {
        if (!_voice->live || !_voice->paused)
            return;
        _voice->paused = false;
        ma_sound_start(&_voice->sound);
    }

    bool SoundInstance::isPlaying() const { return !finished(_voice) && !_voice->paused; }
    bool SoundInstance::isPaused() const { return _voice->live && _voice->paused; }
    bool SoundInstance::isFinished() const { return finished(_voice); }

    void SoundInstance::setVolume(float volume)
    {
        _voice->volume = volume;
        if (_voice->live)
            ma_sound_set_volume(&_voice->sound, volume);
    }

    float SoundInstance::getVolume() const { return _voice->volume; }

    void SoundInstance::setPitch(float pitch)
    {
        _voice->pitch = pitch;
        if (_voice->live)
            ma_sound_set_pitch(&_voice->sound, pitch);
    }

    float SoundInstance::getPitch() const { return _voice->pitch; }

    void SoundInstance::setPan(float pan)
    {
        _voice->pan = pan;
        if (_voice->live)
            ma_sound_set_pan(&_voice->sound, pan);
    }

    float SoundInstance::getPan() const { return _voice->pan; }

    void SoundInstance::setLoop(bool loop)
    {
        if (_voice->live)
            ma_sound_set_looping(&_voice->sound, loop ? MA_TRUE : MA_FALSE);
    }

    bool SoundInstance::getLoop() const
    {
        return _voice->live && ma_sound_is_looping(&_voice->sound);
    }

    float SoundInstance::getPosition() const
    {
        float t = 0;
        if (_voice->live)
            ma_sound_get_cursor_in_seconds(&_voice->sound, &t);
        return t;
    }

    float SoundInstance::getDuration() const
    {
        return _voice->res ? _voice->res->getDuration() : 0;
    }

    void SoundInstance::seek(float seconds)
    {
        if (!_voice->live || !_voice->res)
            return;
        ma_sound_seek_to_pcm_frame(&_voice->sound, (ma_uint64)(seconds * _voice->res->getSampleRate()));
    }

    ResSound* SoundInstance::getResSound() const
    {
        return _voice->res.get();
    }

    namespace sound
    {
        void init(bool silent)
        {
            if (_ready)
                return;

            ma_engine_config config = ma_engine_config_init();
            if (!silent)
            {
                ma_context_config cc = ma_context_config_init();
                // games: mix with other apps' audio and follow the mute switch, and don't ask for the microphone
                cc.coreaudio.sessionCategory = ma_ios_session_category_ambient;
                if (ma_context_init(0, 0, &cc, &_context) == MA_SUCCESS)
                {
                    _hasContext = true;
                    config.pContext = &_context;
                }
                if (ma_engine_init(&config, &_engine) == MA_SUCCESS)
                    _device = true;
                else
                {
                    logs::warning("sound: no output device, sounds play silently");
                    if (_hasContext)
                        ma_context_uninit(&_context);
                    _hasContext = false;
                    config = ma_engine_config_init();
                }
            }

            if (!_device)
            {
                config.noDevice = MA_TRUE;
                config.channels = 2;
                config.sampleRate = 48000;
                if (ma_engine_init(&config, &_engine) != MA_SUCCESS)
                {
                    logs::error("sound: can't start the mixer");
                    return;
                }
                _silent = true;
            }

            for (int i = 0; i < SOUND_GROUPS; ++i)
            {
                ma_sound_group_init(&_engine, 0, 0, &_groups[i]);
                ma_sound_group_set_volume(&_groups[i], _groupVolume[i]);
            }
            ma_engine_set_volume(&_engine, _volume);
            _ready = true;
            _lastUpdate = 0;
            logs::messageln("sound: %s, %d Hz", _device ? "playing" : "silent", (int)ma_engine_get_sample_rate(&_engine));
        }

        void release()
        {
            if (!_ready)
                return;
            for (SoundInstance* s : _all)
                kill(s->_voice);
            _active.clear();
            for (int i = 0; i < SOUND_GROUPS; ++i)
                ma_sound_group_uninit(&_groups[i]);
            ma_engine_uninit(&_engine);
            if (_hasContext)
                ma_context_uninit(&_context);
            _hasContext = false;
            _ready = false;
            _device = false;
            _silent = false;
        }

        void update()
        {
            if (!_ready)
                return;

            if (_silent)
            {
                // advance the mixer by one 16 ms frame, as the autopilot advances time
                static float scratch[768 * 2];
                ma_uint64 frames = ma_engine_get_sample_rate(&_engine) * 16 / 1000;
                while (frames)
                {
                    ma_uint64 n = std::min<ma_uint64>(frames, 768);
                    ma_engine_read_pcm_frames(&_engine, scratch, n, 0);
                    frames -= n;
                }
            }

            for (size_t i = 0; i < _active.size();)
            {
                SoundInstance::Voice* v = _active[i]->_voice;
                if (finished(v))
                {
                    kill(v);
                    _active.erase(_active.begin() + i);
                }
                else
                    ++i;
            }
        }

        void pause()
        {
            if (_ready && _device)
                ma_engine_stop(&_engine);
        }

        void resume()
        {
            if (_ready && _device)
                ma_engine_start(&_engine);
        }

        spSoundInstance play(ResSound* res, const PlayOptions& opt)
        {
            spSoundInstance s = SoundSystem::create();
            if (!_ready || !res)
                return s;
            if (res->isStream() ? res->getEncoded().empty() : !res->getFrames())
            {
                logs::warning("sound '%s' is not loaded", res->getName().c_str());
                return s;
            }

            SoundInstance::Voice* v = s->_voice;
            v->res = res;
            v->stream = res->isStream();
            ma_data_source* source;
            if (v->stream)
            {
                ma_decoder_config dc = ma_decoder_config_init(ma_format_f32, 0, 0);
                const std::vector<uint8_t>& data = res->getEncoded();
                if (ma_decoder_init_memory(&data[0], data.size(), &dc, &v->decoder) != MA_SUCCESS)
                {
                    logs::error("can't decode sound '%s'", res->getName().c_str());
                    return s;
                }
                source = &v->decoder;
            }
            else
            {
                ma_audio_buffer_ref_init(ma_format_f32, res->getChannels(), res->getFrames(), res->getFrameCount(), &v->buffer);
                v->buffer.sampleRate = res->getSampleRate();
                source = &v->buffer;
            }

            ma_uint32 flags = MA_SOUND_FLAG_NO_SPATIALIZATION;
            if (ma_sound_init_from_data_source(&_engine, source, flags, &_groups[opt.group], &v->sound) != MA_SUCCESS)
            {
                if (v->stream)
                    ma_decoder_uninit(&v->decoder);
                else
                    ma_audio_buffer_ref_uninit(&v->buffer);
                logs::error("can't play sound '%s'", res->getName().c_str());
                return s;
            }
            v->live = true;

            s->setVolume(opt.volume);
            s->setPitch(opt.pitch);
            s->setPan(opt.pan);
            ma_sound_set_looping(&v->sound, opt.loop ? MA_TRUE : MA_FALSE);
            if (opt.fadeIn > 0)
                ma_sound_set_fade_in_milliseconds(&v->sound, 0, 1, (ma_uint64)opt.fadeIn);
            ma_sound_start(&v->sound);
            _active.push_back(s);
            return s;
        }

        void setVolume(float volume)
        {
            _volume = volume;
            if (_ready)
                ma_engine_set_volume(&_engine, volume);
        }

        float getVolume() { return _volume; }

        void setGroupVolume(SoundGroup group, float volume)
        {
            _groupVolume[group] = volume;
            if (_ready)
                ma_sound_group_set_volume(&_groups[group], volume);
        }

        float getGroupVolume(SoundGroup group) { return _groupVolume[group]; }

        void stopAll(timeMS fadeOut)
        {
            std::vector<spSoundInstance> active = _active;
            for (spSoundInstance& s : active)
                s->stop(fadeOut);
        }

        void stopAll(ResSound* res)
        {
            for (SoundInstance* s : _all)
                if (s->_voice->res.get() == res)
                    kill(s->_voice);
        }

        int getPlayingCount()
        {
            int n = 0;
            for (spSoundInstance& s : _active)
                if (s->isPlaying())
                    ++n;
            return n;
        }

        bool hasDevice() { return _device; }
    }
}
