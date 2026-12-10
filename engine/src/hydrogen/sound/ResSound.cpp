#include "ResSound.h"
#include "MiniAudio.h"
#include "../res/CreateResourceContext.h"
#include "../res/Resources.h"
#include "../core/file.h"
#include "../core/log.h"

namespace hydrogen
{
    Resource* ResSound::create(CreateResourceContext& context)
    {
        ResSound* rs = new ResSound();
        rs->setName(Resource::extractID(context.node, context.node["file"].asString(), ""));
        rs->init(context.getPath("file"), context.node["stream"].asBool(false));
        setNode(rs, context.node);
        context.resources->add(rs);
        return rs;
    }

    ResSound::ResSound(): _stream(false), _channels(0), _sampleRate(0), _duration(0)
    {
    }

    ResSound::~ResSound()
    {
        sound::stopAll(this);
    }

    void ResSound::init(const std::string& path, bool stream)
    {
        _path = path;
        _stream = stream;
    }

    spSoundInstance ResSound::play(const PlayOptions& opt)
    {
        return sound::play(this, opt);
    }

    float ResSound::getDuration() const
    {
        return _duration;
    }

    void ResSound::_load(LoadResourcesContext*)
    {
        file::buffer bf;
        if (!file::read(_path, bf, ep_show_warning) || bf.data.empty())
            return;

        ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 0, 0);
        ma_decoder decoder;
        if (ma_decoder_init_memory(&bf.data[0], bf.data.size(), &config, &decoder) != MA_SUCCESS)
        {
            logs::error("can't decode sound '%s'", _path.c_str());
            return;
        }

        ma_format format;
        ma_decoder_get_data_format(&decoder, &format, &_channels, &_sampleRate, 0, 0);
        ma_uint64 length = 0;
        ma_decoder_get_length_in_pcm_frames(&decoder, &length);

        if (_stream)
        {
            _encoded.swap(bf.data);
            _duration = _sampleRate ? (float)length / _sampleRate : 0;
        }
        else
        {
            // read everything; the length is a hint, some formats don't know it up front
            _frames.resize((size_t)(length ? length : _sampleRate) * _channels);
            ma_uint64 total = 0;
            for (;;)
            {
                if (total * _channels == _frames.size())
                    _frames.resize(_frames.size() * 2);
                ma_uint64 read = 0;
                ma_uint64 want = _frames.size() / _channels - total;
                ma_decoder_read_pcm_frames(&decoder, &_frames[(size_t)(total * _channels)], want, &read);
                total += read;
                if (read < want)
                    break;
            }
            _frames.resize((size_t)(total * _channels));
            _frames.shrink_to_fit();
            _duration = _sampleRate ? (float)total / _sampleRate : 0;
        }
        ma_decoder_uninit(&decoder);
    }

    void ResSound::_unload()
    {
        sound::stopAll(this);
        std::vector<uint8_t>().swap(_encoded);
        std::vector<float>().swap(_frames);
        _channels = 0;
        _sampleRate = 0;
        _duration = 0;
    }
}
