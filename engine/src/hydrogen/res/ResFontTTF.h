#pragma once
#include "../hydrogen-include.h"
#include "ResFont.h"
#include <map>
#include <memory>
#include <vector>

namespace hydrogen
{
    class FontTTF;
    DECLARE_SMART(ResFontTTF, spResFontTTF);

    /**
    A TrueType/OpenType font rendered at run time with stb_truetype.

        <ttfont file="fonts/Roboto.ttf" size="24" />

    Glyphs are rasterized the first time they are drawn and packed into texture pages. Every pixel
    size a text field needs (its font size times its scale on screen) gets its own set of glyphs,
    so text stays sharp at any size.
    */
    class ResFontTTF: public ResFont
    {
        INHERITED(ResFont);
    public:
        static Resource* create(CreateResourceContext& context);

        ResFontTTF();
        ~ResFontTTF();

        /**loads a font file directly; size is the default font size*/
        bool init(const char* file, int size);

        const Font* getFont(const char* name = 0, int size = 0) const override;
        const Font* getClosestFont(float worldScale, int styleFontSize, float& resScale) const override;

    private:
        void _load(LoadResourcesContext* context) override;
        void _unload() override;
        bool open();

        friend class FontTTF;
        struct face;
        std::string _file;
        std::shared_ptr<face> _face;
        mutable std::map<int, FontTTF*> _fonts;
    };
}
