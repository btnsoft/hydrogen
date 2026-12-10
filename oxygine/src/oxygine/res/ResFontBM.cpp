#include "ResFontBM.h"
#include "CreateResourceContext.h"
#include "Resources.h"
#include "../Font.h"
#include "../Image.h"
#include "../core/NativeTexture.h"
#include "../core/VideoDriver.h"
#include "../core/file.h"
#include "../core/log.h"
#include "../utils/stringUtils.h"
#include <algorithm>
#include <vector>

namespace oxygine
{
    Resource* ResFontBM::create(CreateResourceContext& context)
    {
        ResFontBM* font = new ResFontBM();
        font->_createFont(&context, false, 1);
        setNode(font, context.node);
        context.resources->add(font);
        return font;
    }

    Resource* ResFontBM::createSD(CreateResourceContext& context)
    {
        ResFontBM* font = new ResFontBM();
        font->_createFont(&context, true, 1);
        setNode(font, context.node);
        context.resources->add(font);
        return font;
    }


    ResFontBM::ResFontBM(): _font(0), _format(TF_R8G8B8A8), _premultipliedAlpha(false), _sdf(false)
    {

    }

    ResFontBM::~ResFontBM()
    {
        cleanup();
    }

    const oxygine::Font* ResFontBM::getClosestFont(float worldScale, int styleFontSize, float& resScale) const
    {
        if (!styleFontSize)
            styleFontSize = _size;

        float scale = _size / float(styleFontSize) * _font->getScale();
        resScale = scale;
        return _font;
    }

    void ResFontBM::init(const char* path, bool premultipliedAlpha)
    {
        _premultipliedAlpha = premultipliedAlpha;
        _file = path;
        _createFont(0, false, 1);
    }

    void ResFontBM::initSD(const char* fntPath, int downsample)
    {
        _sdf = true;
        _premultipliedAlpha = true;
        _file = fntPath;
        _createFont(0, true, downsample);
    }

    void ResFontBM::cleanup()
    {
        for (pages::iterator i = _pages.begin(); i != _pages.end(); ++i)
        {
            const page& p = *i;
            p.texture->release();
        }
        _pages.clear();
        delete _font;
        _font = 0;
        _loadCounter = 0;
    }

    void ResFontBM::_restore(Restorable* r, void*)
    {
        void* object = r->_getRestorableObject();
        for (pages::iterator i = _pages.begin(); i != _pages.end(); ++i)
        {
            const page& p = *i;
            if (p.texture.get() == object)
            {
                _loadPage(p, &RestoreResourcesContext::instance);
            }
        }
    }

    void ResFontBM::_loadPage(const page& p, LoadResourcesContext* load_context)
    {
        if (!load_context->isNeedProceed(p.texture))
            return;

        spImage mt = new Image;

        file::buffer bf;
        file::read(p.file, bf);

        mt->init(bf, !_premultipliedAlpha, _format);
        CreateTextureTask opt;
        opt.src = mt;
        opt.dest = p.texture;
        load_context->createTexture(opt);
        p.texture->reg(CLOSURE(this, &ResFontBM::_restore), 0);
    }

    void ResFontBM::_load(LoadResourcesContext* load_context)
    {
        OX_ASSERT(!_pages.empty());
        if (_pages.empty())
            return;

        for (pages::iterator i = _pages.begin(); i != _pages.end(); ++i)
        {
            const page& p = *i;
            _loadPage(p, load_context);

        }
    }

    int ucs2_to_utf8(int ucs2, unsigned char* utf8)
    {
        if (ucs2 < 0x80)
        {
            utf8[0] = ucs2;
            utf8[1] = '\0';
            return 1;
        }
        if (ucs2 >= 0x80  && ucs2 < 0x800)
        {
            utf8[0] = (ucs2 >> 6)   | 0xC0;
            utf8[1] = (ucs2 & 0x3F) | 0x80;
            utf8[2] = '\0';
            return 2;
        }
        if (ucs2 >= 0x800 && ucs2 < 0xFFFF)
        {
            utf8[0] = ((ucs2 >> 12)) | 0xE0;
            utf8[1] = ((ucs2 >> 6) & 0x3F) | 0x80;
            utf8[2] = ((ucs2) & 0x3F) | 0x80;
            utf8[3] = '\0';
            return 3;
        }
        return -1;
    }


    namespace
    {
        // one line of a BMFont text file: a tag and key=value pairs, values optionally quoted
        struct FntLine
        {
            std::string tag;
            std::vector<std::pair<std::string, std::string> > values;

            std::string str(const char* key) const
            {
                for (size_t i = 0; i < values.size(); ++i)
                    if (values[i].first == key)
                        return values[i].second;
                return "";
            }

            int num(const char* key) const { return atoi(str(key).c_str()); }
        };

        FntLine parseFntLine(const char* b, const char* e)
        {
            FntLine line;
            const char* p = b;
            while (p < e && *p == ' ')
                ++p;
            const char* t = p;
            while (p < e && *p != ' ')
                ++p;
            line.tag.assign(t, p);

            while (p < e)
            {
                while (p < e && *p == ' ')
                    ++p;
                const char* k = p;
                while (p < e && *p != '=' && *p != ' ')
                    ++p;
                if (p >= e || *p != '=')
                    continue;
                std::string key(k, p);
                ++p;

                std::string value;
                if (p < e && *p == '"')
                {
                    const char* v = ++p;
                    while (p < e && *p != '"')
                        ++p;
                    value.assign(v, p);
                    if (p < e)
                        ++p;
                }
                else
                {
                    const char* v = p;
                    while (p < e && *p != ' ')
                        ++p;
                    value.assign(v, p);
                }
                line.values.push_back(std::make_pair(key, value));
            }
            return line;
        }
    }

    void ResFontBM::_createFont(CreateResourceContext* context, bool sd, int downsample)
    {
        _sdf = sd;
        if (sd)
            _format = TF_L8;

        if (context)
        {
            JsonValue node = context->node;
            downsample = node["downsample"].asInt(1);
            _premultipliedAlpha = node["premultiplied_alpha"].asBool(_premultipliedAlpha);
            _file = context->getPath("file");
            setName(Resource::extractID(node, _file, ""));
        }

        file::buffer fb;
        file::read(_file, fb);
        if (fb.empty())
            return;

        const char* text = (const char*)fb.getData();
        const char* end = text + fb.getSize();
        if (*text == '<')
        {
            logs::error("%s: BMFont XML is not supported, save the font in the text format", _file.c_str());
            OX_ASSERT(!"BMFont XML is not supported");
            return;
        }

        FntLine info, common;
        std::vector<FntLine> pageLines, chars;
        for (const char* p = text; p < end;)
        {
            const char* e = p;
            while (e < end && *e != '\n' && *e != '\r')
                ++e;
            FntLine line = parseFntLine(p, e);
            if (line.tag == "info")
                info = line;
            else if (line.tag == "common")
                common = line;
            else if (line.tag == "page")
                pageLines.push_back(line);
            else if (line.tag == "char")
                chars.push_back(line);
            p = e;
            while (p < end && (*p == '\n' || *p == '\r'))
                ++p;
        }

        int fontSize = abs(info.num("size")) / downsample;
        int lineHeight = common.num("lineHeight") / downsample;
        int base = common.num("base") / downsample;
        int tw = common.num("scaleW") / downsample;
        int th = common.num("scaleH") / downsample;

        char head[255];
        char tail[255];
        path::split(_file.c_str(), head, tail);

        std::sort(pageLines.begin(), pageLines.end(), [](const FntLine& a, const FntLine& b) { return a.num("id") < b.num("id"); });
        for (size_t i = 0; i < pageLines.size(); ++i)
            addPage(tw, th, head, pageLines[i].str("file").c_str());

        if (!tw)
            load(0);

        Font* font = new Font();
        font->init(getName().c_str(), fontSize, fontSize, lineHeight + fontSize - base, _sdf);
        _size = fontSize;
        _font = font;

        if (context)
            _font->setScale(context->meta["sf"].asFloat(1.0f) / context->scaleFactor);

        for (size_t i = 0; i < chars.size(); ++i)
        {
            const FntLine& c = chars[i];
            int page = c.num("page");
            if (page < 0 || page >= (int)_pages.size())
                continue;

            spTexture t = _pages[page].texture;
            float iw = 1.0f / t->getWidth() / downsample;
            float ih = 1.0f / t->getHeight() / downsample;

            int width = c.num("width");
            int height = c.num("height");

            glyph gl;
            gl.src = RectF(c.num("x") * iw, c.num("y") * ih, width * iw, height * ih);
            gl.sw = width / downsample;
            gl.sh = height / downsample;
            gl.offset_x = c.num("xoffset") / downsample;
            gl.offset_y = c.num("yoffset") / downsample - base;
            gl.advance_x = c.num("xadvance") / downsample;
            gl.advance_y = 0;

            int code = 0;
            ucs2_to_utf8(c.num("id"), (unsigned char*)&code);
            gl.ch = code;
            gl.opt = 0;
            gl.texture = _pages[page].texture;

            _font->addGlyph(gl);
        }

        _font->sortGlyphs();
        _finalize();
    }

    void ResFontBM::addPage(int tw, int th, const char* head, const char* textureFile)
    {
        page p;
        if (*head)
        {
            p.file = head;
            p.file += "//";
        }
        p.file += textureFile;
        p.texture = IVideoDriver::instance->createTexture();
        p.texture->setName(p.file);

        if (tw)
            p.texture->init(0, tw, th, TF_UNDEFINED);

        _pages.push_back(p);
    }

    void ResFontBM::_finalize()
    {
        glyphOptions opt = 0;
        const glyph* g = _font->getGlyph(0xA0, opt);
        if (g)
            return;

        g = _font->getGlyph(' ', opt);
        if (!g)
            return;

        glyph p = *g;
        p.ch = 0xA0;
        _font->addGlyph(p);
    }

    void ResFontBM::_unload()
    {
        OX_ASSERT(!_pages.empty());
        for (pages::iterator i = _pages.begin(); i != _pages.end(); ++i)
        {
            const page& p = *i;
            p.texture->release();
        }
    }

    const Font* ResFontBM::getFont(const char* name, int size) const
    {
        return _font;
    }
}
