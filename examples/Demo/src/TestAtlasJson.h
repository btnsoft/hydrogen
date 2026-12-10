#pragma once
#include "test.h"

// atlases made by other tools: an Aseprite export (frame tags become animations, "reverse" included)
// and a TexturePacker export without tags (frames are grouped by name: walk_0.png, walk_1.png... is "walk")
class TestAtlasJson: public Test
{
public:
    TestAtlasJson()
    {
        TextStyle st;
        st.font = resources.getResFont("nunito");
        st.fontSize = 22;
        st.color = Color::White;

        const char* names[] = {"run", "run_back", "walk"};
        const char* labels[] = {"Aseprite: run", "Aseprite: run_back (reverse)", "TexturePacker: walk"};
        for (int i = 0; i < 3; ++i)
        {
            ResAnim* rs = resources.getResAnim(names[i]);
            spSprite sprite = new Sprite;
            sprite->setResAnim(rs);
            sprite->setPosition(80.0f + i * 260.0f, 180.0f);
            sprite->addTween(TweenAnim(rs), 800, -1);
            sprite->attachTo(_content);

            spTextField text = new TextField;
            text->setStyle(st);
            text->setText(std::string(labels[i]) + "\n" + std::to_string(rs->getTotalFrames()) + " frames");
            text->setPosition(sprite->getX(), 340.0f);
            text->attachTo(_content);
        }
    }
};
