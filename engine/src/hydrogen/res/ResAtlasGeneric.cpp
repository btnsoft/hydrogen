#include "ResAtlasGeneric.h"
#include "Resources.h"
#include "../Image.h"
#include "../core/VideoDriver.h"
#include "../utils/AtlasPacker.h"

namespace hydrogen
{
    int defaultAtlasWidth = 2048;
    int defaultAtlasHeight = 2048;

    void ResAtlasGeneric::_unload()
    {
    }

    void ResAtlasGeneric::_load(LoadResourcesContext*)
    {
    }

    void ResAtlasGeneric::loadAtlas(CreateResourceContext& context)
    {
        JsonValue node = context.node;
        loadBase(node);

        AtlasPacker::Options opt;
        opt.width = node["width"].asInt(defaultAtlasWidth);
        opt.height = node["height"].asInt(defaultAtlasHeight);
        opt.format = string2TextureFormat(node["format"].asString("8888").c_str());
        opt.hitTest = context.alphaHitTest;

        AtlasPacker packer;
        packer.pack(node["images"], [&](const std::string& file) { return context.resolve(file); }, opt);
        _hitTestBuffer.swap(packer.hitTest);

        for (size_t i = 0; i < packer.pages.size(); ++i)
        {
            Image* page = packer.pages[i].get();
            atlas atl;
            atl.base = IVideoDriver::instance->createTexture();
            atl.base->setName(i == 0 ? getName() : context.folder);
            _atlasses.push_back(atl);

            CreateTextureTask task;
            task.linearFilter = _linearFilter;
            task.clamp2edge = _clamp2edge;
            task.src = page;
            task.dest = atl.base;
            LoadResourcesContext::get()->createTexture(task);
        }

        float s = context.scaleFactor;
        for (const AtlasPacker::Packed& packed : packer.images)
        {
            if (packed.file.empty())
            {
                createEmpty(packed.image, context);
                continue;
            }
            if (!packed.columns)
                continue;

            ResAnim* ra = new ResAnim(this);
            animationFrames frames;
            frames.reserve(packed.frames.size());
            for (size_t n = 0; n < packed.frames.size(); ++n)
            {
                const AtlasPacker::Frame& fr = packed.frames[n];
                Image* page = packer.pages[fr.page].get();
                float iw = 1.0f / page->getWidth();
                float ih = 1.0f / page->getHeight();

                RectF srcRect(fr.rect.pos.x * iw, fr.rect.pos.y * ih, fr.rect.size.x * iw, fr.rect.size.y * ih);
                RectF destRect(fr.offset.cast<Vector2>(), fr.rect.size.cast<Vector2>() * s);

                Diffuse df;
                df.base = _atlasses[fr.page].base;

                AnimationFrame frame;
                int column = (int)n % packed.columns;
                int row = (int)n / packed.columns;
                frame.init2(ra, column, row, df, srcRect, destRect, packed.frameSize.cast<Vector2>() * s);

                if (fr.hitTest >= 0)
                {
                    HitTestData ht = fr.mask;
                    ht.data = &_hitTestBuffer[fr.hitTest];
                    frame.setHitTestData(ht);
                }
                frames.push_back(frame);
            }

            init_resAnim(ra, packed.file, packed.image);
            ra->init(frames, packed.columns, s, 1.0f / s);
            ra->setParent(this);
            context.resources->add(ra, context.options->_shortenIDS);
        }
    }
}
