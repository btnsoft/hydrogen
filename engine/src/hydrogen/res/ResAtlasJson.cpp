#include "ResAtlasJson.h"
#include "Resources.h"
#include "../core/file.h"
#include "../core/log.h"
#include "../utils/stringUtils.h"
#include <algorithm>
#include <stdlib.h>

extern "C"
{
#include "../utils/cdecode.h"
}

namespace hydrogen
{
    namespace
    {
        struct Frame
        {
            std::string name;
            int page = 0;
            Rect rect;          // in the texture
            Rect trimmed;       // where rect goes in the untrimmed frame
            Point size;         // the untrimmed frame
            bool rotated = false;
            std::string hitTest;
        };

        struct Tag
        {
            std::string name;
            std::vector<int> frames;
            int columns = 0;
        };

        Rect readRect(const JsonValue& v)
        {
            return Rect(v["x"].asInt(), v["y"].asInt(), v["w"].asInt(), v["h"].asInt());
        }

        void readFrame(const JsonValue& f, const std::string& name, int page, std::vector<Frame>& frames)
        {
            Frame fr;
            fr.name = name;
            fr.page = page;
            fr.rect = readRect(f["frame"]);
            fr.rotated = f["rotated"].asBool(false);
            JsonValue sss = f["spriteSourceSize"];
            fr.trimmed = sss ? readRect(sss) : Rect(0, 0, fr.rect.size.x, fr.rect.size.y);
            JsonValue ss = f["sourceSize"];
            fr.size = ss ? Point(ss["w"].asInt(), ss["h"].asInt()) : fr.rect.size;
            fr.hitTest = f["hitTest"].asString();
            frames.push_back(fr);
        }

        void readFrames(const JsonValue& list, int page, std::vector<Frame>& frames)
        {
            if (list.isArray())
            {
                for (JsonValue f : list)
                    readFrame(f, f["filename"].asString(), page, frames);
            }
            else
                list.forEachMember([&](const std::string& name, const JsonValue& f) { readFrame(f, name, page, frames); });
        }

        // "run_12.png" -> "run", 12; "idle" -> "idle", -1
        std::string groupName(const std::string& frame, int& number)
        {
            std::string s = frame;
            size_t dot = s.rfind('.');
            if (dot != std::string::npos && dot > 0 && s.find('/', dot) == std::string::npos)
                s.erase(dot);
            size_t end = s.size();
            while (end > 0 && isdigit((unsigned char)s[end - 1]))
                --end;
            if (end == s.size() || end == 0)
            {
                number = -1;
                return s;
            }
            number = atoi(s.c_str() + end);
            while (end > 0 && (s[end - 1] == '_' || s[end - 1] == '-' || s[end - 1] == ' ' || s[end - 1] == '.'))
                --end;
            return s.substr(0, end);
        }
    }

    bool ResAtlasJson::init(CreateResourceContext& context, const std::string& file, const JsonValue& images)
    {
        loadBase(context.node);

        file::buffer bf;
        if (!file::read(file, bf, ep_show_error))
            return false;
        JsonDocument doc;
        std::string error;
        if (!doc.parse(bf.getData(), bf.getSize(), &error))
        {
            logs::error("%s: %s", file.c_str(), error.c_str());
            return false;
        }
        JsonValue root = doc.root();
        std::string folder = path::extractFolder(file);

        TextureFormat tf = string2TextureFormat(context.node["format"].asString("8888").c_str());

        // pages: one texture each
        std::vector<Frame> frames;
        JsonValue meta = root["meta"];
        if (root["textures"].isArray())
        {
            int page = 0;
            for (JsonValue t : root["textures"])
            {
                addAtlas(tf, folder + t["image"].asString(), "", t["size"]["w"].asInt(), t["size"]["h"].asInt());
                readFrames(t["frames"], page++, frames);
            }
        }
        else
        {
            addAtlas(tf, folder + meta["image"].asString(), "", meta["size"]["w"].asInt(), meta["size"]["h"].asInt());
            readFrames(root["frames"], 0, frames);
        }

        // the texture's pixels per pixel of the source images
        float textureScale = (float)atof(meta["scale"].asString("1").c_str());
        if (meta["scale"].isNumber())
            textureScale = meta["scale"].asFloat(1.0f);
        if (textureScale <= 0)
            textureScale = 1.0f;

        // animations
        std::vector<Tag> tags;
        for (JsonValue t : meta["frameTags"])
        {
            Tag tag;
            tag.name = t["name"].asString();
            tag.columns = t["columns"].asInt();
            int from = t["from"].asInt(), to = t["to"].asInt();
            for (int i = from; i <= to && i < (int)frames.size(); ++i)
                tag.frames.push_back(i);
            std::string dir = t["direction"].asString("forward");
            if (dir == "reverse")
                std::reverse(tag.frames.begin(), tag.frames.end());
            if (dir == "pingpong")
                for (int i = to - 1; i > from; --i)
                    tag.frames.push_back(i);
            tags.push_back(tag);
        }
        if (tags.empty())
        {
            // group by name, numbered frames in order of their number
            std::vector<std::vector<std::pair<int, int>>> groups;
            for (int i = 0; i < (int)frames.size(); ++i)
            {
                int number;
                std::string name = groupName(frames[i].name, number);
                size_t g = 0;
                while (g < tags.size() && tags[g].name != name)
                    ++g;
                if (g == tags.size())
                {
                    tags.push_back(Tag());
                    tags.back().name = name;
                    groups.push_back(std::vector<std::pair<int, int>>());
                }
                groups[g].push_back(std::make_pair(number, i));
            }
            for (size_t g = 0; g < tags.size(); ++g)
            {
                std::stable_sort(groups[g].begin(), groups[g].end());
                for (auto& p : groups[g])
                    tags[g].frames.push_back(p.second);
            }
        }

        // the entries of the list it was packed from, in the order of the tags; empty ones have no tag
        std::vector<JsonValue> entries;
        for (JsonValue image : images)
        {
            if (imageFile(image).empty())
                createEmpty(image, context);
            else
                entries.push_back(image);
        }

        float s = context.scaleFactor / textureScale;
        for (size_t t = 0; t < tags.size(); ++t)
        {
            const Tag& tag = tags[t];
            if (tag.frames.empty())
                continue;
            int columns = tag.columns > 0 ? tag.columns : (int)tag.frames.size();

            ResAnim* ra = new ResAnim(this);
            animationFrames anim;
            for (size_t n = 0; n < tag.frames.size(); ++n)
            {
                const Frame& fr = frames[tag.frames[n]];
                if (fr.rotated)
                {
                    logs::error("%s: frame '%s' is rotated; pack without rotation", file.c_str(), fr.name.c_str());
                    continue;
                }
                const atlas& atl = _atlasses[fr.page];
                float iw = 1.0f / atl.base->getWidth();
                float ih = 1.0f / atl.base->getHeight();
                RectF src(fr.rect.pos.x * iw, fr.rect.pos.y * ih, fr.rect.size.x * iw, fr.rect.size.y * ih);
                RectF dest(fr.trimmed.pos.cast<Vector2>() * s, fr.rect.size.cast<Vector2>() * s);

                Diffuse df;
                df.base = atl.base;
                AnimationFrame frame;
                int column = (int)n % columns;
                int row = (int)n / columns;
                frame.init2(ra, column, row, df, src, dest, fr.size.cast<Vector2>() * s);

                if (!fr.hitTest.empty() && context.alphaHitTest)
                {
                    // one bit per 4x4 pixels of the untrimmed frame, rows padded to 32 bits
                    HitTestData ht;
                    ht.w = (short)((fr.size.x + 3) / 4);
                    ht.h = (short)((fr.size.y + 3) / 4);
                    ht.pitch = (unsigned char)(((ht.w + 31) / 32) * 4);
                    std::vector<unsigned char> bits(fr.hitTest.size() * 3 / 4 + 4);
                    base64_decodestate state;
                    base64_init_decodestate(&state);
                    int len = base64_decode_block(fr.hitTest.c_str(), (int)fr.hitTest.size(), (char*)&bits[0], &state);
                    if (len >= ht.pitch * ht.h)
                    {
                        _hitTest.push_back(std::vector<unsigned char>());
                        _hitTest.back().swap(bits);
                        ht.data = &_hitTest.back()[0];
                        frame.setHitTestData(ht);
                    }
                }
                anim.push_back(frame);
            }

            if (t < entries.size())
                init_resAnim(ra, imageFile(entries[t]), entries[t]);
            else
                ra->setName(tag.name);
            ra->init(anim, columns, context.scaleFactor, 1.0f / s);
            ra->setParent(this);
            context.resources->add(ra, context.options->_shortenIDS);
        }
        return true;
    }
}
