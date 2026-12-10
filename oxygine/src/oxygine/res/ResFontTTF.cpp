#include "ResFontTTF.h"
#include "CreateResourceContext.h"
#include "Resources.h"
#include "../Font.h"
#include "../core/ImageData.h"
#include "../core/NativeTexture.h"
#include "../core/VideoDriver.h"
#include "../core/file.h"
#include "../core/log.h"
#include <cmath>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../stb/stb_truetype.h"

namespace oxygine
{
    // the font file, shared by every pixel size
    struct ResFontTTF::face
    {
        file::buffer data;
        stbtt_fontinfo info;
    };

    // one pixel size of a TrueType font: rasterizes glyphs on demand into texture pages
    class FontTTF: public Font
    {
    public:
        FontTTF(std::shared_ptr<ResFontTTF::face> f, const char* name, int pixelSize): _face(f), _pixelSize(pixelSize)
        {
            _px = stbtt_ScaleForPixelHeight(&_face->info, (float)pixelSize);
            int ascent, descent, lineGap;
            stbtt_GetFontVMetrics(&_face->info, &ascent, &descent, &lineGap);
            int lineSkip = (int)std::lround((ascent - descent + lineGap) * _px);
            init(name, pixelSize, lineSkip, lineSkip);
            // pages large enough for a couple of hundred glyphs of this size
            _pageSize = pixelSize <= 20 ? 256 : pixelSize <= 56 ? 512 : 1024;
        }

    protected:
        bool loadGlyph(int code, glyph& g, const glyphOptions& opt) override
        {
            int cp = decode(code);
            if (cp < 0)
                return false;

            int index = stbtt_FindGlyphIndex(&_face->info, cp);
            if (!index && cp != 0xFFFD)
                index = stbtt_FindGlyphIndex(&_face->info, 0xFFFD); // replacement character, else .notdef

            int advance, lsb;
            stbtt_GetGlyphHMetrics(&_face->info, index, &advance, &lsb);
            int x0, y0, x1, y1;
            stbtt_GetGlyphBitmapBox(&_face->info, index, _px, _px, &x0, &y0, &x1, &y1);
            int w = x1 - x0, h = y1 - y0;

            g.ch = code;
            g.opt = 0;
            g.sw = (short)w;
            g.sh = (short)h;
            g.offset_x = (short)x0;
            g.offset_y = (short)y0; // from the baseline, negative is up
            g.advance_x = (short)std::lround(advance * _px);
            g.advance_y = 0;

            if (w <= 0 || h <= 0)
            {
                // nothing to draw (space): still needs a texture for the text renderer
                if (!_page)
                    newPage();
                g.sw = g.sh = 0;
                g.src = RectF(0, 0, 0, 0);
                g.texture = _page;
                return true;
            }

            const int pad = 1;
            if (w + pad * 2 > _pageSize || h + pad * 2 > _pageSize)
            {
                logs::error("ttfont: glyph %d too large for a %d px page", cp, _pageSize);
                return false;
            }
            if (!_page || _x + w + pad > _pageSize)
            {
                _x = pad;
                _y += _rowHeight + pad;
                _rowHeight = 0;
            }
            if (!_page || _y + h + pad > _pageSize)
                newPage();

            std::vector<unsigned char> alpha(w * h);
            stbtt_MakeGlyphBitmap(&_face->info, alpha.data(), w, h, w, _px, _px, index);
            // premultiplied white, like the bitmap fonts
            std::vector<unsigned char> rgba(w * h * 4);
            for (int i = 0; i < w * h; ++i)
                rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = rgba[i * 4 + 3] = alpha[i];
            ImageData src(w, h, w * 4, TF_R8G8B8A8, rgba.data());
            _page->updateRegion(_x, _y, src);

            float iw = 1.0f / _pageSize;
            g.src = RectF(_x * iw, _y * iw, w * iw, h * iw);
            g.texture = _page;

            _x += w + pad;
            if (h > _rowHeight)
                _rowHeight = h;
            return true;
        }

    private:
        void newPage()
        {
            _page = IVideoDriver::instance->createTexture();
            _page->init(_pageSize, _pageSize, TF_R8G8B8A8);
            _page->setLinearFilter(true);
            _page->setClamp2Edge(true);
            // start transparent
            std::vector<unsigned char> zero(_pageSize * _pageSize * 4, 0);
            _page->updateRegion(0, 0, ImageData(_pageSize, _pageSize, _pageSize * 4, TF_R8G8B8A8, zero.data()));
            _pages.push_back(_page);
            _x = 1;
            _y = 1;
            _rowHeight = 0;
        }

        // the text code stores a character as its UTF-8 bytes packed into an int
        static int decode(int code)
        {
            const unsigned char* b = (const unsigned char*)&code;
            if (b[0] < 0x80)
                return b[0];
            if ((b[0] & 0xE0) == 0xC0)
                return ((b[0] & 0x1F) << 6) | (b[1] & 0x3F);
            if ((b[0] & 0xF0) == 0xE0)
                return ((b[0] & 0x0F) << 12) | ((b[1] & 0x3F) << 6) | (b[2] & 0x3F);
            return -1;
        }

        std::shared_ptr<ResFontTTF::face> _face;
        int _pixelSize;
        float _px;
        int _pageSize;
        spNativeTexture _page;
        std::vector<spNativeTexture> _pages;
        int _x = 1;
        int _y = 1;
        int _rowHeight = 0;
    };


    Resource* ResFontTTF::create(CreateResourceContext& context)
    {
        pugi::xml_node node = context.walker.getNode();
        ResFontTTF* font = new ResFontTTF();
        font->_file = context.walker.getPath("file");
        font->_size = node.attribute("size").as_int(24);
        font->setName(Resource::extractID(node, font->_file, ""));
        setNode(font, node);
        context.resources->add(font);
        return font;
    }

    ResFontTTF::ResFontTTF()
    {
    }

    ResFontTTF::~ResFontTTF()
    {
        _unload();
    }

    bool ResFontTTF::init(const char* file, int size)
    {
        _file = file;
        _size = size;
        setName(file);
        return open();
    }

    bool ResFontTTF::open()
    {
        if (_face)
            return true;
        std::shared_ptr<face> f = std::make_shared<face>();
        file::read(_file, f->data);
        if (f->data.empty())
            return false;
        const unsigned char* d = f->data.data.data();
        if (!stbtt_InitFont(&f->info, d, stbtt_GetFontOffsetForIndex(d, 0)))
        {
            logs::error("ttfont: '%s' is not a TrueType or OpenType font", _file.c_str());
            return false;
        }
        _face = f;
        return true;
    }

    void ResFontTTF::_load(LoadResourcesContext*)
    {
        open();
    }

    void ResFontTTF::_unload()
    {
        for (auto& i : _fonts)
            delete i.second;
        _fonts.clear();
        _face.reset();
    }

    const Font* ResFontTTF::getFont(const char* name, int size) const
    {
        if (size <= 0)
            size = _size;
        if (size > 512)
            size = 512;
        auto it = _fonts.find(size);
        if (it != _fonts.end())
            return it->second;
        if (!const_cast<ResFontTTF*>(this)->open())
            return 0;
        FontTTF* font = new FontTTF(_face, getName().c_str(), size);
        _fonts[size] = font;
        return font;
    }

    const Font* ResFontTTF::getClosestFont(float worldScale, int styleFontSize, float& resScale) const
    {
        if (!styleFontSize)
            styleFontSize = _size;
        // rasterize at the size the text has on screen, then scale back to local units. Above 32 px
        // sizes go up in steps of 12% (drawn a little smaller, still sharp), so text that is scaled
        // in an animation reuses a handful of glyph sets instead of making one per frame
        float wanted = styleFontSize * worldScale;
        int pixels = (int)std::lround(wanted);
        if (pixels < 4)
            pixels = 4;
        if (pixels > 32)
        {
            float step = 32;
            while (step < wanted)
                step *= 1.12f;
            pixels = (int)std::lround(step);
        }
        resScale = pixels / float(styleFontSize);
        return getFont(0, pixels);
    }
}
