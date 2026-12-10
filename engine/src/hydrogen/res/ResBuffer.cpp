#include "ResBuffer.h"
#include "CreateResourceContext.h"
#include "Resources.h"

namespace hydrogen
{
    Resource* ResBuffer::create(CreateResourceContext& context)
    {
        ResBuffer* rs = new ResBuffer();
        rs->setName(Resource::extractID(context.node, context.node["file"].asString(), ""));
        rs->init(context.getPath("file").c_str());
        setNode(rs, context.node);

        context.resources->add(rs);

        return rs;
    }


    ResBuffer::ResBuffer()
    {

    }

    ResBuffer::~ResBuffer()
    {

    }

    void ResBuffer::init(const char* file)
    {
        _path = file;
    }

    void ResBuffer::_load(LoadResourcesContext*)
    {
        file::read(_path, _buffer);
    }

    void ResBuffer::_unload()
    {
        _buffer.data.clear();
    }
}
