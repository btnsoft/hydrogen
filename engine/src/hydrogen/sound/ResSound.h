#pragma once
#include "../hydrogen-include.h"
#include "../res/Resource.h"
#include "Sound.h"
#include <stdint.h>
#include <string>
#include <vector>

namespace hydrogen
{
    DECLARE_SMART(ResSound, spResSound);

    /**
    A sound in a resource list: {"type": "sound", "file": "click.wav"}. WAV, MP3, FLAC and Ogg Vorbis.
    It is decoded when it is loaded, which suits short effects. With "stream": true it is kept
    encoded and decoded while it plays: use that for music.
    */
    class ResSound: public Resource
    {
        INHERITED(Resource);
    public:
        static Resource* create(CreateResourceContext&);

        ResSound();
        ~ResSound();

        void init(const std::string& path, bool stream);

        spSoundInstance play(const PlayOptions& opt = PlayOptions());

        bool isStream() const { return _stream; }
        /**in seconds, once loaded*/
        float getDuration() const;

        // used by the mixer
        const std::vector<uint8_t>& getEncoded() const { return _encoded; }
        const float* getFrames() const { return _frames.empty() ? 0 : &_frames[0]; }
        uint64_t getFrameCount() const { return _channels ? _frames.size() / _channels : 0; }
        unsigned int getChannels() const { return _channels; }
        unsigned int getSampleRate() const { return _sampleRate; }

    private:
        void _load(LoadResourcesContext*) override;
        void _unload() override;

        std::string _path;
        bool _stream;
        std::vector<uint8_t> _encoded;  // stream
        std::vector<float> _frames;     // decoded, interleaved
        unsigned int _channels;
        unsigned int _sampleRate;
        float _duration;
    };
}
