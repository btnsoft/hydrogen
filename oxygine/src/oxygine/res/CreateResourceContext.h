#pragma once
#include "../oxygine-include.h"
#include "../core/Object.h"
#include "../json/JsonValue.h"
#include <string>

namespace oxygine
{
    /** What a resource type's create function gets: the resource's entry in the list and,
        for prebuilt atlases, its part of the prebuilt meta file. */
    class CreateResourceContext
    {
    public:
        Resources* resources = 0;
        /** path of the resource list */
        const std::string* listFile = 0;
        /** folder of the prebuilt data of this resource type ("<list>.ox/<type>/") */
        const std::string* prebuilt_folder = 0;
        const ResourcesLoadOptions* options = 0;

        /** the resource's entry in the list */
        JsonValue node;
        /** its prebuilt meta; empty when nothing was prebuilt */
        JsonValue meta;

        /** prepended to every path (ResourcesLoadOptions::prebuiltImagesFolder) */
        std::string root;
        /** folder the entry's paths are relative to: the list's folder plus the entry's "folder" */
        std::string folder;

        float scaleFactor = 1.0f;
        bool load = true;
        bool alphaHitTest = true;

        /** path of a file named in the entry */
        std::string getPath(const char* key) const { return resolve(node[key].asString()); }
        /** path of a file relative to the entry's folder */
        std::string resolve(const std::string& file) const;
    };

    DECLARE_SMART(Image, spImage);
    DECLARE_SMART(NativeTexture, spNativeTexture);


    class CreateTextureTask
    {
    public:
        CreateTextureTask();

        spImage src;
        spNativeTexture dest;
        bool linearFilter;
        bool clamp2edge;

        void ready() const;
    };

    /**internal class*/
    class LoadResourcesContext
    {
    public:
        static LoadResourcesContext* get();

        virtual ~LoadResourcesContext() {}


        virtual void createTexture(const CreateTextureTask& opt) = 0;
        virtual bool isNeedProceed(spNativeTexture t) = 0;
    };

    class SingleThreadResourcesContext: public LoadResourcesContext
    {
    public:
        static SingleThreadResourcesContext instance;
        void createTexture(const CreateTextureTask& opt) override;
        bool isNeedProceed(spNativeTexture t) override;
    };

    class MTLoadingResourcesContext : public LoadResourcesContext
    {
    public:
        static MTLoadingResourcesContext instance;
        void createTexture(const CreateTextureTask& opt) override;
        bool isNeedProceed(spNativeTexture t) override;
    };

    class RestoreResourcesContext: public LoadResourcesContext
    {
    public:
        static RestoreResourcesContext instance;
        void createTexture(const CreateTextureTask& opt) override;
        bool isNeedProceed(spNativeTexture t) override;
    };
}
