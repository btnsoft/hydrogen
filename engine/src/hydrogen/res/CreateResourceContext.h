#pragma once
#include "../hydrogen-include.h"
#include "../core/Object.h"
#include "../json/JsonValue.h"
#include <string>

namespace hydrogen
{
    /** What a resource type's create function gets: the resource's entry in the list and,
        for an atlas packed ahead of time, the file it was packed to. */
    class CreateResourceContext
    {
    public:
        Resources* resources = 0;
        /** path of the resource list */
        const std::string* listFile = 0;
        const ResourcesLoadOptions* options = 0;

        /** the resource's entry in the list */
        JsonValue node;
        /** "<prebuiltFolder>/<list name>.atlas/<entry index>.json" when `hydrogen atlas` packed this entry, else empty */
        std::string prebuilt;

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
