#pragma once
#include "ResAtlas.h"

namespace hydrogen
{
    /** an atlas packed when the list is loaded, from the entry's "images" */
    class ResAtlasGeneric : public ResAtlas
    {
    public:
        void loadAtlas(CreateResourceContext& context);

        void _load(LoadResourcesContext*) override;
        void _unload() override;
    };
}
