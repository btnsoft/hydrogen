#pragma once
#include "../hydrogen-include.h"
#include "CreateResourceContext.h"
#include "ResAnim.h"
#include "Resource.h"

namespace hydrogen
{
    class ResAtlas: public Resource
    {
        INHERITED(Resource);
    public:
        static Resource* create(CreateResourceContext& context);
        struct atlas
        {
            spNativeTexture base;
            std::string base_path;

            spNativeTexture alpha;
            std::string alpha_path;
        };


        ResAtlas();
        ~ResAtlas();

        void addAtlas(TextureFormat tf, const std::string& base, const std::string& alpha, int w, int h);

        const atlas& getAtlas(int i) const {return _atlasses[i];}
        int          getNum() const { return (int)_atlasses.size(); }

    protected:
        void _restore(Restorable* r, void* user);

        void _load(LoadResourcesContext*) override;
        void _unload() override;

        //void loadAtlas(CreateResourceContext& context);
        ResAnim* createEmpty(const JsonValue& image, CreateResourceContext& context);
        static void init_resAnim(ResAnim* rs, const std::string& file, const JsonValue& image);
        /** an entry of "images" is a file name or an object with "file" */
        static std::string imageFile(const JsonValue& image) { return image.isString() ? image.asString() : image["file"].asString(); }

    protected:
        //settings from the resource list
        bool _linearFilter;
        bool _clamp2edge;

        void loadBase(const JsonValue& node);

        std::vector<unsigned char> _hitTestBuffer;

        typedef std::vector<atlas> atlasses;
        atlasses _atlasses;
    };

    typedef void(*load_texture_hook)(const std::string& file, spNativeTexture nt, bool linearFilter, bool clamp2edge, LoadResourcesContext* load_context);
    void set_load_texture_hook(load_texture_hook);
    void load_texture_internal(const std::string& file, spNativeTexture nt, bool linearFilter, bool clamp2edge, LoadResourcesContext* load_context);
}
