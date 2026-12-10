#include "ResAtlasPrebuilt.h"
#include "Resources.h"
#include "../core/UberShaderProgram.h"

extern "C"
{
#include "../utils/cdecode.h"
}

namespace oxygine
{

    ResAtlasPrebuilt::ResAtlasPrebuilt(CreateResourceContext& context)
    {
        JsonValue node = context.node;
        JsonValue meta = context.meta;

        std::string format = node["format"].asString("8888");

        loadBase(node);

        TextureFormat tf = string2TextureFormat(format.c_str());

        JsonValue ht = meta["ht"];
        if (ht)
        {
            std::string data = ht["data"].asString();
            int len = ht["len"].asInt();
            base64_decodestate state;
            base64_init_decodestate(&state);
            _hitTestBuffer.resize(len * 3 / 4 + 1);
            if (len)
                base64_decode_block(data.c_str(), len, (char*)&_hitTestBuffer.front(), &state);
        }

        bool compressed = false;

        for (JsonValue texture : meta["textures"])
        {
            std::string file = texture["file"].asString();
            int w = texture["w"].asInt();
            int h = texture["h"].asInt();

            std::string file_format = texture["format"].asString();
            if (!file_format.empty())
                compressed = isCompressedFormat(string2TextureFormat(file_format.c_str()));

            std::string alpha_file = texture["alpha"].asString();
            if (!alpha_file.empty())
                alpha_file = *context.prebuilt_folder + alpha_file;

            addAtlas(tf, *context.prebuilt_folder + file, alpha_file, w, h);
        }

        JsonValue metaImages = meta["images"];
        size_t index = 0;
        for (JsonValue image : node["images"])
        {
            JsonValue meta_frames = metaImages[index++];

            std::string file = imageFile(image);
            if (file.empty())
            {
                createEmpty(image, context);
                continue;
            }

            OX_ASSERT(meta_frames && "Prebuilt atlases are out of date. Rebuild them with tools/oxyresbuild.py.");

            int columns = 0;
            int rows = 0;
            int frame_width = 0;
            int frame_height = 0;
            float frame_scale = 1.0f;

            std::string frame_size = meta_frames["fs"].asString();
            sscanf(frame_size.c_str(), "%d,%d,%d,%d,%f", &columns, &rows,
                   &frame_width, &frame_height,
                   &frame_scale);

            HitTestData adata;
            std::string alpha = meta_frames["ht"].asString();
            if (!alpha.empty())
            {
                int ad_w, ad_h, ad_pos, ad_size;
                sscanf(alpha.c_str(), "%d,%d,%d,%d", &ad_pos, &ad_size, &ad_w, &ad_h);
                adata.w = ad_w;
                adata.h = ad_h;
                adata.pitch = ad_size / ad_h;
                adata.data = &_hitTestBuffer[ad_pos];
            }

            if (columns)
            {
                animationFrames frames;
                int frames_count = rows * columns;
                frames.reserve(frames_count);

                ResAnim* ra = new ResAnim(this);


                std::string framesText = meta_frames["frames"].asString();
                char* frames_data = &framesText[0];


                const char* begin = frames_data;
                while (*frames_data)
                {
                    if (*frames_data == ';')
                    {
                        *frames_data = 0;
                        int id = 0;
                        int x = 0;
                        int y = 0;

                        int bbox_x = 0;
                        int bbox_y = 0;
                        int bbox_w = 0;
                        int bbox_h = 0;

                        sscanf(begin, "%d,%d,%d,%d,%d,%d,%d", &id, &x, &y, &bbox_x, &bbox_y, &bbox_w, &bbox_h);

                        begin = frames_data + 1;

                        spNativeTexture& texture = _atlasses[id].base;
                        spNativeTexture& alpha = _atlasses[id].alpha;

                        float iw = 1.0f / texture->getWidth();
                        float ih = 1.0f / texture->getHeight();

                        RectF srcRect(x * iw, y * ih, bbox_w * iw, bbox_h * ih);

                        float fs = frame_scale;
                        RectF destRect(
                            Vector2((float)bbox_x, (float)bbox_y) * fs,
                            Vector2((float)bbox_w, (float)bbox_h) * fs
                        );

                        AnimationFrame frame;
                        Diffuse df;
                        df.base = texture;
                        df.alpha = alpha;

                        //compressed data could not be premultiplied
                        //df.premultiplied = !compressed;

                        if (compressed)
                            df.flags |= UberShaderProgram::ALPHA_PREMULTIPLY;

                        if (alpha)
                            df.flags |= UberShaderProgram::SEPARATE_ALPHA;

                        size_t n = frames.size();
                        int column = n % columns;
                        int row = (int)(n / columns);

                        frame.init2(ra, column, row, df,
                                    srcRect, destRect,
                                    Vector2((float)frame_width, (float)frame_height));
                        if (adata.pitch)
                        {
                            frame.setHitTestData(adata);
                            adata.data += adata.h * adata.pitch;
                        }

                        frames.push_back(frame);
                        if ((int)frames.size() >= frames_count)
                            break;
                    }

                    ++frames_data;
                }

                init_resAnim(ra, file, image);

                ra->init(frames, columns, context.scaleFactor, 1.0f / frame_scale);
                ra->setParent(this);
                context.resources->add(ra, context.options->_shortenIDS);
            }
        }
    }
}