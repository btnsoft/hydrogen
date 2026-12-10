#include "JsonResources.h"
#include "../utils/stringUtils.h"
#include "../json/json.h"
#include <cstdlib>

namespace oxygine
{
    namespace jsonres
    {
        namespace
        {
            std::string str(const json_string_s* s)
            {
                return std::string(s->string, s->string_size);
            }

            std::string join(const std::string& a, const std::string& b)
            {
                if (a.empty())
                    return b;
                if (b.empty())
                    return a;
                return a + "/" + b;
            }

            std::string resolve(const std::string& folder, const std::string& file)
            {
                std::string p = path::normalize(join(folder, file));
                while (!p.empty() && p[0] == '/')
                    p.erase(p.begin());
                return p;
            }

            struct Reader
            {
                std::string error;

                bool fail(const std::string& what, const json_value_s* v)
                {
                    const json_value_ex_s* ex = (const json_value_ex_s*)v;
                    error = what + " (line " + std::to_string(ex->line_no) + ")";
                    return false;
                }

                // a scalar value as attribute text; false for objects and arrays
                bool scalar(const json_value_s* v, std::string& out, bool& skip)
                {
                    skip = false;
                    switch (v->type)
                    {
                        case json_type_string: out = str((json_string_s*)v->payload); return true;
                        case json_type_number:
                        {
                            const json_number_s* n = (json_number_s*)v->payload;
                            out.assign(n->number, n->number_size);
                            return true;
                        }
                        case json_type_true: out = "true"; return true;
                        case json_type_false: out = "false"; return true;
                        case json_type_null: skip = true; return true;
                        default: return false;
                    }
                }

                // copies the keys of obj to node as attributes, except the ones handled by the caller
                bool attributes(const json_object_s* obj, pugi::xml_node node, const std::string& base)
                {
                    for (json_object_element_s* e = obj->start; e; e = e->next)
                    {
                        std::string key = str(e->name);
                        if (key == "type" || key == "folder" || key == "images")
                            continue;

                        std::string value;
                        bool skip;
                        if (!scalar(e->value, value, skip))
                            return fail("'" + key + "' must be a string, number or boolean", e->value);
                        if (skip)
                            continue;
                        if (key == "file")
                            value = resolve(base, value);
                        node.append_attribute(key.c_str()) = value.c_str();
                    }
                    return true;
                }

                bool images(const json_value_s* v, pugi::xml_node atlas, const std::string& base)
                {
                    if (v->type != json_type_array)
                        return fail("'images' must be an array", v);

                    for (json_array_element_s* e = ((json_array_s*)v->payload)->start; e; e = e->next)
                    {
                        pugi::xml_node image = atlas.append_child("image");
                        if (e->value->type == json_type_string)
                            image.append_attribute("file") = resolve(base, str((json_string_s*)e->value->payload)).c_str();
                        else if (e->value->type == json_type_object)
                        {
                            if (!attributes((json_object_s*)e->value->payload, image, base))
                                return false;
                        }
                        else
                            return fail("an image is a file name or an object", e->value);
                    }
                    return true;
                }

                bool entry(const json_value_s* v, pugi::xml_node root, const std::string& folder)
                {
                    if (v->type != json_type_object)
                        return fail("a resource must be an object", v);
                    const json_object_s* obj = (json_object_s*)v->payload;

                    std::string type, sub;
                    const json_value_s* imgs = 0;
                    for (json_object_element_s* e = obj->start; e; e = e->next)
                    {
                        std::string key = str(e->name);
                        if (key == "type" || key == "folder")
                        {
                            if (e->value->type != json_type_string)
                                return fail("'" + key + "' must be a string", e->value);
                            (key == "type" ? type : sub) = str((json_string_s*)e->value->payload);
                        }
                        else if (key == "images")
                            imgs = e->value;
                    }

                    if (type.empty())
                        return fail("a resource needs a 'type'", v);

                    std::string base = join(folder, sub);
                    pugi::xml_node node = root.append_child(type.c_str());
                    if (!attributes(obj, node, base))
                        return false;

                    if (imgs)
                    {
                        if (type != "atlas")
                            return fail("only an atlas has 'images'", imgs);
                        return images(imgs, node, base);
                    }
                    return true;
                }
            };
        }

        bool read(const char* text, size_t size, const std::string& folder, pugi::xml_document& doc, std::string& error)
        {
            json_parse_result_s result;
            json_value_s* json = json_parse_ex(text, size,
                                               json_parse_flags_allow_location_information,
                                               0, 0, &result);
            if (!json)
            {
                error = "invalid JSON at line " + std::to_string(result.error_line_no) +
                        ", column " + std::to_string(result.error_row_no);
                return false;
            }

            Reader reader;
            pugi::xml_node root = doc.append_child("resources");
            bool ok = true;

            const json_value_s* list = 0;
            if (json->type == json_type_object)
            {
                for (json_object_element_s* e = ((json_object_s*)json->payload)->start; e; e = e->next)
                {
                    if (str(e->name) == "resources")
                        list = e->value;
                    else
                        ok = reader.fail("unknown key '" + str(e->name) + "'", e->value);
                }
            }

            if (ok && (!list || list->type != json_type_array))
                ok = reader.fail("the file needs a \"resources\" array", list ? list : json);

            if (ok)
            {
                for (json_array_element_s* e = ((json_array_s*)list->payload)->start; e && ok; e = e->next)
                    ok = reader.entry(e->value, root, folder);
            }

            free(json);
            if (!ok)
                error = reader.error;
            return ok;
        }
    }
}
