#pragma once
#include "../hydrogen-include.h"
#include "../core/Object.h"
#include "../json/JsonValue.h"
#include <string>

namespace hydrogen
{
    DECLARE_SMART(Resource, spResource);
    class Resource: public Object
    {
        INHERITED(Object);
    public:
        Resource();
        ~Resource();

        /**Loads resource heavy data into memory*/
        void load(LoadResourcesContext* context = 0);
        /**Unloads heavy data from memory.
        All internal Objects (fonts, textures, sounds etc) remain valid but not usable (can't be displayed, played etc).
        */
        void unload();

        /**Returns a key of the resource's entry in the resource list. Use it for per animation constants like duration, offsets, delays.*/
        JsonValue           getAttribute(const char* attr) const { return _node[attr]; }
        JsonValue           getNode() const {return _node;}
        bool                getUseLoadCounter() const {return _useLoadCounter;}
        int                 getLoadCounter() const { return _loadCounter; }
        Resource*           getParent() const {return _parent;}


        void setUseLoadCounter(bool v) {_useLoadCounter = v;}
        void setParent(Resource* p) {_parent = p;}

        /**returns the entry's "id", else the file name without folder and extension, else def*/
        static std::string extractID(const JsonValue& node, const std::string& file, const std::string& def);
        static std::string extractID(const std::string& file);

    protected:
        static void setNode(Resource* res, const JsonValue& node) {res->_node = node;}

        virtual void _load(LoadResourcesContext* context = 0) = 0;
        virtual void _unload() = 0;

        Resource* _parent;

        int _loadCounter;
        bool _useLoadCounter;

        JsonValue _node;

    private:
        //non copyable
        Resource(const Resource&);
        const Resource& operator=(const Resource&);
    };
}


