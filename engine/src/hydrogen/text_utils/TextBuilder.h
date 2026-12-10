#pragma  once
#include "../hydrogen-include.h"
#include <string>

namespace hydrogen
{
    namespace text
    {
        class Node;

        class TextBuilder
        {
        public:
            TextBuilder();
            virtual ~TextBuilder();

            text::Node* parse(const std::string& str);
        };
    }
}