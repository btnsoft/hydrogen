#pragma once
#include "../hydrogen-include.h"
#include "../core/Object.h"

namespace hydrogen
{
    class ResSound;
    DECLARE_SMART(SoundInstance, spSoundInstance);

    enum SoundGroup
    {
        SOUND_EFFECTS,
        SOUND_MUSIC,
        SOUND_GROUPS
    };

    struct PlayOptions
    {
        float volume = 1.0f;
        float pitch = 1.0f;     // 2 plays an octave higher and twice as fast
        float pan = 0.0f;       // -1 left, 1 right
        bool loop = false;
        timeMS fadeIn = 0;
        SoundGroup group = SOUND_EFFECTS;
    };

    /**
    A playing sound, returned by ResSound::play and sound::play. Keep it to change or stop the
    sound while it plays; letting it go doesn't stop the sound. Once it has finished it does nothing.
    */
    class SoundInstance: public Object
    {
        INHERITED(Object);
    public:
        ~SoundInstance();

        void stop(timeMS fadeOut = 0);
        void pause();
        void resume();

        /**playing, or fading out*/
        bool isPlaying() const;
        bool isPaused() const;
        /**ended, was stopped, or its ResSound was unloaded*/
        bool isFinished() const;

        void setVolume(float volume);
        float getVolume() const;
        void setPitch(float pitch);
        float getPitch() const;
        void setPan(float pan);
        float getPan() const;
        void setLoop(bool loop);
        bool getLoop() const;

        /**in seconds*/
        float getPosition() const;
        float getDuration() const;
        void seek(float seconds);

        ResSound* getResSound() const;

        struct Voice;
        Voice* _voice;  // internal

    private:
        friend class SoundSystem;
        SoundInstance();
    };

    /**
    The mixer, started with the engine. Plays sounds through the default output device; when the
    autopilot runs, or there is no device, it mixes into nothing and advances 16 ms each frame, so
    scripted runs hear (and report) the same thing every time. HYDROGEN_SOUND=device or silent
    overrides that choice.
    */
    namespace sound
    {
        spSoundInstance play(ResSound*, const PlayOptions& opt = PlayOptions());

        /**every sound*/
        void setVolume(float volume);
        float getVolume();
        void setGroupVolume(SoundGroup group, float volume);
        float getGroupVolume(SoundGroup group);

        void stopAll(timeMS fadeOut = 0);
        /**the number of sounds playing*/
        int getPlayingCount();
        /**false when there is no output device: sounds still "play", silently*/
        bool hasDevice();

        // used by the engine
        void init(bool silent);
        void release();
        void update();
        void pause();
        void resume();
        void stopAll(ResSound*);
    }
}
