#include "CreateResourceContext.h"
#include "../Image.h"
#include "../core/NativeTexture.h"
#include "../core/ThreadDispatcher.h"
#include "../core/hydrogen.h"
#include "../utils/stringUtils.h"

namespace hydrogen
{
    LoadResourcesContext* LoadResourcesContext::get()
    {
        LoadResourcesContext* mtcontext = &MTLoadingResourcesContext::instance;
        LoadResourcesContext* scontext = &SingleThreadResourcesContext::instance;
        return core::isMainThread() ? scontext : mtcontext;
    }

    CreateTextureTask::CreateTextureTask(): linearFilter(true), clamp2edge(true)
    {
    }

    void CreateTextureTask::ready() const
    {
        if (!linearFilter)
            dest->setLinearFilter(linearFilter);
        if (!clamp2edge)
            dest->setClamp2Edge(clamp2edge);
    }

    std::string CreateResourceContext::resolve(const std::string& file) const
    {
        std::string p = folder.empty() ? file : folder + "/" + file;
        p = path::normalize(p);
        while (!p.empty() && p[0] == '/')
            p.erase(p.begin());
        return root + p;
    }

    RestoreResourcesContext RestoreResourcesContext::instance;
    void RestoreResourcesContext::createTexture(const CreateTextureTask& opt)
    {
        opt.dest->init(opt.src->lock(), false);
        opt.ready();
    }

    bool RestoreResourcesContext::isNeedProceed(spNativeTexture t)
    {
        return true;
    }

    SingleThreadResourcesContext SingleThreadResourcesContext::instance;

    void SingleThreadResourcesContext::createTexture(const CreateTextureTask& opt)
    {
        opt.dest->init(opt.src->lock(), false);
        opt.ready();
    }

    bool SingleThreadResourcesContext::isNeedProceed(spNativeTexture t)
    {
        return t->getHandle() == 0;
    }


    MTLoadingResourcesContext MTLoadingResourcesContext::instance;

    void copyTexture(const ThreadDispatcher::message& msg)
    {
        const CreateTextureTask* task = (const CreateTextureTask*)msg.cbData;


        Image* src = task->src.get();
        NativeTexture* dest = task->dest.get();

        bool done = false;

        if (isCompressedFormat(src->getFormat()))
        {
            dest->init(src->lock(), false);
            done = true;
        }
        else
        {

            Rect textureRect(0, 0, src->getWidth(), src->getHeight());

            if (dest->getHandle() == 0)
                dest->init(textureRect.getWidth(), textureRect.getHeight(), src->getFormat());

            dest->updateRegion(0, 0, src->lock());
        }

        task->ready();
    }

    void MTLoadingResourcesContext::createTexture(const CreateTextureTask& opt)
    {
        core::getMainThreadDispatcher().sendCallback(0, 0, copyTexture, (void*)&opt);
        //core::getMainThreadDispatcher().postCallback(0, 0, 0, copyTexture, (void*)&opt);
    }

    bool MTLoadingResourcesContext::isNeedProceed(spNativeTexture t)
    {
        return t->getHandle() == 0;
    }
}
