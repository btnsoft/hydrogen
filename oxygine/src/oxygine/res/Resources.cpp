#include "Resources.h"
#include "CreateResourceContext.h"
#include "ResAnim.h"
#include "ResFont.h"
#include "Resource.h"
#include "../core/file.h"
#include "../core/log.h"
#include "../json/JsonValue.h"
#include "../utils/stringUtils.h"
#include <algorithm>
#include <stdarg.h>
#include <stdio.h>

//#define FS_LOG(...) logs::warning(__VA_ARGS__)
#define FS_LOG(...) {}

namespace oxygine
{
    Resources::registeredResources Resources::_registeredResources;
    ResAnim* _defaultMissingRS = 0;

    void Resources::registerResourceType(Resources::createResourceCallback creationCallback, const char* resTypeID)
    {
        registeredResource r;
        r.cb = creationCallback;
        strcpy(r.id, resTypeID);

        registeredResources::iterator it = std::lower_bound(_registeredResources.begin(), _registeredResources.end(), r.id, registeredResource::comparePred2);
        if (it != _registeredResources.end())
        {
            if (!strcmp(it->id, resTypeID))
            {
                OX_ASSERT(!"resource already registered");
                return;
            }
        }
        _registeredResources.insert(it, r);

        /*
        for (it = _registeredResources.begin(); it != _registeredResources.end(); ++it)
        {
            registeredResource *q = &(*it);
            int er =0 ;
        }
        */
    }

    void Resources::unregisterResourceType(const char* resTypeID)
    {
        registeredResources::iterator it = std::lower_bound(_registeredResources.begin(), _registeredResources.end(), resTypeID, registeredResource::comparePred2);
        if (it != _registeredResources.end())
        {
            if (!strcmp(it->id, resTypeID))
            {
                _registeredResources.erase(it);
                return;
            }
        }
        OX_ASSERT(!"can't find resource type");
    }

    void Resources::setDefaultMissingResAnim(ResAnim* rs)
    {
        _defaultMissingRS = rs;
    }

    Resources::Resources()
    {
    }

    Resources::~Resources()
    {
        free();
    }

    ResAnim* Resources::getResAnim(const std::string& id, error_policy ep) const
    {
        return getT<ResAnim>(id, ep, _defaultMissingRS);
    }

    ResFont* Resources::getResFont(const std::string& id, error_policy ep) const
    {
        return getT<ResFont>(id, ep);
    }

    void Resources::load(ResLoadedCallback cb)
    {
        inherited::load(0);
        //if (cb)
        //  cb(thi)
    }

    void Resources::unload()
    {
        inherited::unload();
    }

    void Resources::_load(LoadResourcesContext* context)
    {
        for (resources::iterator i = _resources.begin(); i != _resources.end(); ++i)
        {
            Resource* res = (*i).get();
            //logs::messageln("loading res: %s", res->getName().c_str());
            res->load(context);
            //if (cb)
            //  cb(res);
        }
    }

    void Resources::_unload()
    {
        for (resources::iterator i = _resources.begin(); i != _resources.end(); ++i)
        {
            Resource* res = (*i).get();
            res->unload();
        }
    }

    void Resources::free()
    {
        _resourcesMap.clear();
        _resources.clear();

        for (size_t i = 0; i < _docs.size(); ++i)
            delete _docs[i];
        _docs.clear();

        __freeName();
    }

    bool Resources::isEmpty() const
    {
        return _docs.empty();
    }

    void Resources::updateName(const std::string& filename)
    {
        char head[256];
        char tail[256];
        path::split(filename.c_str(), head, tail);

        setName(tail);
    }


    class ObjectBasePredicate
    {
    public:
        bool operator()(const ObjectBase* res, const char* name) const
        {
            return strcmp(res->getName().c_str(), name) < 0;
        }

        bool operator()(const spResource& res, const char* name) const
        {
            return strcmp(res->getName().c_str(), name) < 0;
        }

        bool operator()(const spResource& resA, const spResource& resB) const
        {
            return strcmp(resA->getName().c_str(), resB->getName().c_str()) < 0;
        }

        bool operator()(const char* name, const ObjectBase* res) const
        {
            return strcmp(res->getName().c_str(), name) < 0;
        }

        bool operator()(const ObjectBase* resA, const ObjectBase* resB) const
        {
            return strcmp(resA->getName().c_str(), resB->getName().c_str()) < 0;
        }
    };


    bool Resources::loadFile(const std::string& listFile, const ResourcesLoadOptions& opt)
    {
        _name = listFile;
        _loadCounter = opt._loadCompletely ? 1 : 0;

        file::buffer fb;
        if (!file::read(listFile, fb))
        {
            logs::error("can't read resource list: '%s'", listFile.c_str());
            OX_ASSERT(!"can't read resource list");
            return false;
        }

        updateName(listFile);

        JsonDocument* doc = new JsonDocument;
        _docs.push_back(doc);

        std::string error;
        if (!doc->parse(fb.getData(), fb.getSize(), &error))
        {
            logs::error("%s: %s", listFile.c_str(), error.c_str());
            OX_ASSERT(!"invalid resource list");
            return false;
        }

        JsonValue list = doc->root()["resources"];
        if (!list.isArray())
        {
            logs::error("%s: needs a \"resources\" array", listFile.c_str());
            OX_ASSERT(!"invalid resource list");
            return false;
        }

        char listFolder[255];
        char listName[255];
        path::split(listFile.c_str(), listFolder, listName);

        // atlases packed ahead of time by oxyresbuild: <prebuiltFolder>/<list name>.ox/meta.json
        std::string prebuilt_folder = path::normalize(opt._prebuilFolder + "/" + listName + ".ox/");
        if (prebuilt_folder[0] == '/')
            prebuilt_folder.erase(prebuilt_folder.begin());

        JsonValue metaList;
        std::string metaFile = prebuilt_folder + "meta.json";
        if (file::exists(metaFile.c_str()))
        {
            file::buffer fbMeta;
            file::read(metaFile, fbMeta);
            JsonDocument* meta = new JsonDocument;
            _docs.push_back(meta);
            if (!meta->parse(fbMeta.getData(), fbMeta.getSize(), &error))
                logs::error("%s: %s", metaFile.c_str(), error.c_str());
            OX_ASSERT(meta->root()["version"].asInt() == 3 && "Prebuilt atlases are out of date. Rebuild them with tools/oxyresbuild.py.");
            metaList = meta->root()["resources"];
        }

        size_t index = 0;
        for (JsonValue entry : list)
        {
            JsonValue meta = metaList[index++];

            std::string type = entry["type"].asString();
            registeredResources::iterator i = std::lower_bound(_registeredResources.begin(), _registeredResources.end(), type.c_str());
            if (i == _registeredResources.end() || strcmp(i->id, type.c_str()))
            {
                logs::error("%s: unknown resource type '%s'", listFile.c_str(), type.c_str());
                OX_ASSERT(!"unknown resource type");
                continue;
            }

            CreateResourceContext context;
            context.resources = this;
            context.listFile = &listFile;
            context.options = &opt;
            context.node = entry;
            context.meta = meta;
            context.root = opt._prebuiltImagesFolder;

            std::string sub = entry["folder"].asString();
            context.folder = listFolder;
            if (!sub.empty())
                context.folder = context.folder.empty() ? sub : context.folder + "/" + sub;

            context.scaleFactor = entry["scale_factor"].asFloat(1.0f);
            context.load = entry["load"].asBool(opt._loadCompletely);
            context.alphaHitTest = entry["hit_test"].asBool(true);

            std::string prebuilt_type_folder = prebuilt_folder + type + "/";
            context.prebuilt_folder = &prebuilt_type_folder;

            Resource* res = i->cb(context);
            OX_ASSERT(res);
            if (!res)
                continue;

            res->setUseLoadCounter(opt._useLoadCounter);
            if (context.load)
                res->load(0);
            res->setParent(this);
            _resources.push_back(res);
        }

        return true;
    }

    void Resources::collect(resources& r)
    {
        for (resourcesMap::const_iterator i = _resourcesMap.cbegin(); i != _resourcesMap.cend(); ++i)
        {
            spResource res = i->second;
            r.push_back(res);
        }

    }

    void Resources::add(Resource* r, bool accessByShortenID)
    {
        OX_ASSERT(r);
        if (!r)
            return;

        std::string name = lower(r->getName());
        r->setName(name);
        _resourcesMap[name] = r;

        if (accessByShortenID)
        {
            std::string shortName = path::extractFileName(name);
            if (shortName != name)
            {
#ifdef OX_DEBUG
                OX_ASSERT(_resourcesMap.find(shortName) == _resourcesMap.end());
                if (_resourcesMap.find(shortName) != _resourcesMap.end())
                {
                    logs::error("short resource name '%s' conflicts with '%s'", r->getName().c_str(), _resourcesMap[shortName]->getName().c_str());
                }
#endif

                _resourcesMap[shortName] = r;
            }
        }
    }


    void Resources::print() const
    {
        logs::message("resources:\n");
        for (resourcesMap::const_iterator i = _resourcesMap.cbegin(); i != _resourcesMap.cend(); ++i)
        {
            spResource res = i->second;
            logs::messageln("%s", res->getName().c_str());
        }

        /*
        unsigned n = _resourcesMap.bucket_count();

        for (unsigned i=0; i<n; ++i) {
            logs::message("bucket %d: ", i);
            for (auto it = _resourcesMap.begin(i); it!=_resourcesMap.end(i); ++it)
                logs::message("%s, ", it->first.c_str());
            logs::messageln(" ");
        }
        */
    }

    Resources::resources& Resources::_getResources()
    {
        return _resources;
    }

    Resources::resourcesMap& Resources::_getResourcesMap()
    {
        return _resourcesMap;
    }

    Resource* Resources::get(const std::string& id_, error_policy ep, Resource* defIfNotFound) const
    {
        std::string id = lower(id_);

        resourcesMap::const_iterator it = _resourcesMap.find(id);

        if (it != _resourcesMap.end())
        {
            return it->second.get();
        }

        handleErrorPolicy(ep, "can't find resource: '%s' in '%s'", id.c_str(), _name.c_str());
        if (ep == ep_show_error)
            return defIfNotFound;
        return 0;
    }
}
