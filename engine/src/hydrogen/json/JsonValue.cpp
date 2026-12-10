#include "JsonValue.h"
#include "json.h"
#include <cstdlib>
#include <cstring>

namespace hydrogen
{
    JsonValue::JsonValue(const json_value_s* v) : _v(v && v->type != json_type_null ? v : 0)
    {
    }

    bool JsonValue::isString() const { return _v && _v->type == json_type_string; }
    bool JsonValue::isNumber() const { return _v && _v->type == json_type_number; }
    bool JsonValue::isBool() const { return _v && (_v->type == json_type_true || _v->type == json_type_false); }
    bool JsonValue::isObject() const { return _v && _v->type == json_type_object; }
    bool JsonValue::isArray() const { return _v && _v->type == json_type_array; }

    JsonValue JsonValue::operator[](const char* key) const
    {
        if (!isObject())
            return JsonValue();
        size_t len = strlen(key);
        for (const json_object_element_s* e = ((const json_object_s*)_v->payload)->start; e; e = e->next)
            if (e->name->string_size == len && !memcmp(e->name->string, key, len))
                return JsonValue(e->value);
        return JsonValue();
    }

    JsonValue JsonValue::operator[](size_t index) const
    {
        if (!isArray())
            return JsonValue();
        const json_array_element_s* e = ((const json_array_s*)_v->payload)->start;
        for (; e && index; e = e->next)
            --index;
        return e ? JsonValue(e->value) : JsonValue();
    }

    size_t JsonValue::size() const
    {
        if (isArray())
            return ((const json_array_s*)_v->payload)->length;
        if (isObject())
            return ((const json_object_s*)_v->payload)->length;
        return 0;
    }

    std::string JsonValue::memberName(size_t i) const
    {
        if (!isObject())
            return "";
        const json_object_element_s* e = ((const json_object_s*)_v->payload)->start;
        for (; e && i; e = e->next)
            --i;
        return e ? std::string(e->name->string, e->name->string_size) : "";
    }

    JsonValue JsonValue::member(size_t i) const
    {
        if (!isObject())
            return JsonValue();
        const json_object_element_s* e = ((const json_object_s*)_v->payload)->start;
        for (; e && i; e = e->next)
            --i;
        return e ? JsonValue(e->value) : JsonValue();
    }

    std::string JsonValue::asString(const std::string& def) const
    {
        if (!_v)
            return def;
        switch (_v->type)
        {
            case json_type_string:
            {
                const json_string_s* s = (const json_string_s*)_v->payload;
                return std::string(s->string, s->string_size);
            }
            case json_type_number:
            {
                const json_number_s* n = (const json_number_s*)_v->payload;
                return std::string(n->number, n->number_size);
            }
            case json_type_true: return "true";
            case json_type_false: return "false";
            default: return def;
        }
    }

    int JsonValue::asInt(int def) const
    {
        if (!isNumber() && !isString())
            return isBool() ? (int)asBool() : def;
        std::string s = asString();
        char* end;
        long v = strtol(s.c_str(), &end, 10);
        if (end == s.c_str())
            return def;
        if (*end == '.' || *end == 'e' || *end == 'E')
            return (int)strtod(s.c_str(), 0);
        return (int)v;
    }

    unsigned int JsonValue::asUInt(unsigned int def) const
    {
        if (!isNumber() && !isString())
            return def;
        std::string s = asString();
        char* end;
        unsigned long v = strtoul(s.c_str(), &end, 10);
        return end == s.c_str() ? def : (unsigned int)v;
    }

    float JsonValue::asFloat(float def) const
    {
        if (!isNumber() && !isString())
            return def;
        std::string s = asString();
        char* end;
        double v = strtod(s.c_str(), &end);
        return end == s.c_str() ? def : (float)v;
    }

    bool JsonValue::asBool(bool def) const
    {
        if (!_v)
            return def;
        if (_v->type == json_type_true)
            return true;
        if (_v->type == json_type_false)
            return false;
        if (isNumber())
            return asFloat() != 0;
        if (isString())
        {
            std::string s = asString();
            if (s == "true" || s == "1" || s == "yes")
                return true;
            if (s == "false" || s == "0" || s == "no")
                return false;
        }
        return def;
    }

    JsonValue JsonValue::iterator::operator*() const { return JsonValue(_e->value); }
    JsonValue::iterator& JsonValue::iterator::operator++() { _e = _e->next; return *this; }

    JsonValue::iterator JsonValue::begin() const
    {
        return iterator(isArray() ? ((const json_array_s*)_v->payload)->start : 0);
    }

    JsonDocument::~JsonDocument()
    {
        free(_root);
    }

    bool JsonDocument::parse(const void* text, size_t size, std::string* error)
    {
        free(_root);
        json_parse_result_s result;
        _root = json_parse_ex(text, size, json_parse_flags_default, 0, 0, &result);
        if (!_root && error)
            *error = "invalid JSON at line " + std::to_string(result.error_line_no) +
                     ", column " + std::to_string(result.error_row_no);
        return _root != 0;
    }
}
