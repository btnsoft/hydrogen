#include "TextBuilder.h"
#include "Node.h"
#include "../core/log.h"
#include <cstring>
#include "../utils/stringUtils.h"

namespace hydrogen
{
    namespace text
    {
        TextBuilder::TextBuilder()
        {

        }

        TextBuilder::~TextBuilder()
        {

        }

        namespace
        {
            // tagged text: <div c="ff0000" opt="..">...</div>, <br/>, <![CDATA[...]]>, &lt; &gt; &amp; &quot; &apos; &#N;
            class TagParser
            {
            public:
                TagParser(const std::string& s) : _p(s.c_str()), _end(s.c_str() + s.size()) {}

                bool parse(text::Node* root)
                {
                    children(root, "");
                    return _ok && _p == _end;
                }

            private:
                const char* _p;
                const char* _end;
                bool _ok = true;

                static bool space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

                static void utf8(std::string& out, unsigned long cp)
                {
                    if (cp < 0x80) out += (char)cp;
                    else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                    else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                    else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                }

                static std::string decode(const char* b, const char* e)
                {
                    std::string out;
                    while (b < e)
                    {
                        if (*b == '&')
                        {
                            const char* semi = b + 1;
                            while (semi < e && *semi != ';' && semi - b < 12)
                                ++semi;
                            if (semi < e && *semi == ';')
                            {
                                std::string ent(b + 1, semi);
                                bool known = true;
                                if (ent == "lt") out += '<';
                                else if (ent == "gt") out += '>';
                                else if (ent == "amp") out += '&';
                                else if (ent == "quot") out += '"';
                                else if (ent == "apos") out += '\'';
                                else if (ent.size() > 1 && ent[0] == '#')
                                {
                                    bool hex = ent[1] == 'x' || ent[1] == 'X';
                                    utf8(out, strtoul(ent.c_str() + (hex ? 2 : 1), 0, hex ? 16 : 10));
                                }
                                else
                                    known = false;
                                if (known)
                                {
                                    b = semi + 1;
                                    continue;
                                }
                            }
                        }
                        out += *b++;
                    }
                    return out;
                }

                bool starts(const char* s) const
                {
                    size_t n = strlen(s);
                    return (size_t)(_end - _p) >= n && !memcmp(_p, s, n);
                }

                // reads children until </closing> (or the end when closing is empty)
                void children(text::Node* parent, const std::string& closing)
                {
                    while (_ok && _p < _end)
                    {
                        if (*_p != '<')
                        {
                            const char* b = _p;
                            while (_p < _end && *_p != '<')
                                ++_p;
                            parent->appendNode(new text::TextNode(decode(b, _p).c_str()));
                        }
                        else if (starts("<![CDATA["))
                        {
                            const char* b = _p + 9;
                            const char* e = b;
                            while (e + 3 <= _end && memcmp(e, "]]>", 3))
                                ++e;
                            if (e + 3 > _end)
                            {
                                _ok = false;
                                return;
                            }
                            if (e > b)
                                parent->appendNode(new text::TextNode(std::string(b, e).c_str()));
                            _p = e + 3;
                        }
                        else if (starts("<!--"))
                        {
                            const char* e = _p + 4;
                            while (e + 3 <= _end && memcmp(e, "-->", 3))
                                ++e;
                            _p = e + 3 <= _end ? e + 3 : _end;
                        }
                        else if (starts("</"))
                        {
                            _p += 2;
                            const char* b = _p;
                            while (_p < _end && *_p != '>' && !space(*_p))
                                ++_p;
                            std::string name(b, _p);
                            while (_p < _end && *_p != '>')
                                ++_p;
                            if (_p < _end)
                                ++_p;
                            _ok = name == closing;
                            return;
                        }
                        else
                            element(parent);
                    }
                    _ok = _ok && closing.empty();
                }

                void element(text::Node* parent)
                {
                    ++_p;
                    const char* b = _p;
                    while (_p < _end && !space(*_p) && *_p != '>' && *_p != '/')
                        ++_p;
                    std::string name(b, _p);

                    DivNode::attributes attrs;
                    bool closed = false;
                    while (_p < _end)
                    {
                        while (_p < _end && space(*_p))
                            ++_p;
                        if (_p >= _end)
                            break;
                        if (*_p == '>')
                        {
                            ++_p;
                            break;
                        }
                        if (*_p == '/')
                        {
                            closed = true;
                            while (_p < _end && *_p != '>')
                                ++_p;
                            if (_p < _end)
                                ++_p;
                            break;
                        }

                        const char* nb = _p;
                        while (_p < _end && !space(*_p) && *_p != '=' && *_p != '>' && *_p != '/')
                            ++_p;
                        std::string key(nb, _p);
                        while (_p < _end && space(*_p))
                            ++_p;
                        if (key.empty() || _p >= _end || *_p != '=')
                        {
                            _ok = false;
                            return;
                        }
                        ++_p;
                        while (_p < _end && space(*_p))
                            ++_p;
                        if (_p >= _end || (*_p != '"' && *_p != '\''))
                        {
                            _ok = false;
                            return;
                        }
                        char q = *_p++;
                        const char* vb = _p;
                        while (_p < _end && *_p != q)
                            ++_p;
                        attrs.push_back(std::make_pair(key, decode(vb, _p)));
                        if (_p < _end)
                            ++_p;
                    }

                    text::Node* node;
                    if (name == "div")
                        node = new text::DivNode(attrs);
                    else if (name == "br")
                        node = new text::BrNode();
                    else
                        node = new text::Node;
                    parent->appendNode(node);

                    if (!closed && name != "br")
                        children(node, name);
                }
            };
        }

        text::Node* TextBuilder::parse(const std::string& st)
        {
            text::Node* root = new text::Node;
            TagParser parser(st);
            if (!parser.parse(root))
            {
                logs::warning("can't parse tagged text: %s", st.c_str());
                delete root;
                root = new text::Node;
                root->appendNode(new text::TextNode(st.c_str()));
            }
            return root;
        }
    }
}