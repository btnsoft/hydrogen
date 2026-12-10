#pragma once
#include <cstddef>
#include <string>

struct json_value_s;
struct json_array_element_s;

namespace hydrogen
{
    /** Read-only view of a value in a JsonDocument, valid while the document lives.

        Lookups never fail: a missing key, an index past the end or a lookup on the wrong type
        give an empty value, and the as...() getters of an empty value return their default.
        Getters convert where it makes sense: asInt() of "12" is 12, asBool() of 1 or "true" is
        true, asString() of 12 is "12". */
    class JsonValue
    {
    public:
        JsonValue() : _v(0) {}
        explicit JsonValue(const json_value_s* v);

        bool empty() const { return !_v; }
        explicit operator bool() const { return _v != 0; }

        bool isString() const;
        bool isNumber() const;
        bool isBool() const;
        bool isObject() const;
        bool isArray() const;

        /** Member of an object */
        JsonValue operator[](const char* key) const;
        /** Element of an array */
        JsonValue operator[](size_t index) const;
        /** Number of elements of an array or members of an object */
        size_t size() const;

        std::string asString(const std::string& def = "") const;
        int asInt(int def = 0) const;
        unsigned int asUInt(unsigned int def = 0) const;
        float asFloat(float def = 0) const;
        bool asBool(bool def = false) const;

        /** for (JsonValue v : array) */
        class iterator
        {
        public:
            explicit iterator(const json_array_element_s* e) : _e(e) {}
            JsonValue operator*() const;
            iterator& operator++();
            bool operator!=(const iterator& o) const { return _e != o._e; }
        private:
            const json_array_element_s* _e;
        };
        iterator begin() const;
        iterator end() const { return iterator(0); }

        /** Calls f(name, value) for each member of an object */
        template<class F>
        void forEachMember(F f) const
        {
            for (size_t i = 0, n = size(); i < n; ++i)
                f(memberName(i), member(i));
        }

        std::string memberName(size_t i) const;
        JsonValue member(size_t i) const;

    private:
        const json_value_s* _v;
    };

    /** Parsed JSON text */
    class JsonDocument
    {
    public:
        JsonDocument() : _root(0) {}
        ~JsonDocument();
        JsonDocument(const JsonDocument&) = delete;
        JsonDocument& operator = (const JsonDocument&) = delete;

        /** On failure returns false and, when error is given, describes where */
        bool parse(const void* text, size_t size, std::string* error = 0);
        JsonValue root() const { return JsonValue(_root); }

    private:
        json_value_s* _root;
    };
}
