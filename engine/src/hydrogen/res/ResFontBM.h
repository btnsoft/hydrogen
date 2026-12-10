#pragma once
#include "../hydrogen-include.h"
#include "ResFont.h"
#include "../core/Texture.h"
#include <vector>

namespace hydrogen
{
    class ResFontBM: public ResFont
    {
    public:
        static Resource* create(CreateResourceContext& context);
        static Resource* createSD(CreateResourceContext& context);

        ResFontBM();
        ~ResFontBM();

        /**loads a BMFont .fnt file in the text format*/
        void init(const char* fntPath, bool premultipliedAlpha = false);
        void initSD(const char* fntPath, int downsample);

        void cleanup();

        const Font* getFont(const char* name = 0, int size = 0) const override;
        const Font* getClosestFont(float worldScale, int styleFontSize, float& resScale) const override;

    private:
        struct page
        {
            std::string file;
            spNativeTexture texture;
        };

        void addPage(int tw, int th, const char* head, const char* file);

        void _loadPage(const page& p, LoadResourcesContext*);
        void _load(LoadResourcesContext*) override;
        void _unload() override;
        void _restore(Restorable*, void*);
        void _createFont(CreateResourceContext* context, bool sd, int downsample);
        void _finalize();

        typedef std::vector<page> pages;
        pages _pages;
        Font* _font;
        bool _sdf;

        TextureFormat _format;

        std::string _file;
        bool _premultipliedAlpha;
    };
}
