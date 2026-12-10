#pragma once
#include "test.h"

// text from a .ttf file, rasterized at run time at whatever size it is shown
class TestTrueTypeFont: public Test
{
public:
    TestTrueTypeFont()
    {
        ResFont* font = resources.getResFont("nunito");

        const int sizes[] = {12, 16, 24, 32, 48, 64};
        float y = 80;
        for (int size : sizes)
        {
            spTextField t = new TextField;
            TextStyle st;
            st.font = font;
            st.fontSize = size;
            st.color = Color::White;
            t->setStyle(st);
            t->setText(std::to_string(size) + " px: Pijamal\xc4\xb1 hasta ya\xc4\x9f\xc4\xb1z \xc5\x9fof\xc3\xb6re \xc3\xa7" "abucak g\xc3\xbcvendi.");
            t->setPosition(20, y);
            t->attachTo(_content);
            y += size * 1.4f;
        }

        // grows to four times its size and stays sharp: every size gets its own glyphs
        spTextField big = new TextField;
        TextStyle st;
        st.font = font;
        st.fontSize = 32;
        st.color = Color(255, 200, 60);
        st.hAlign = TextStyle::HALIGN_MIDDLE;
        st.vAlign = TextStyle::VALIGN_MIDDLE;
        big->setStyle(st);
        big->setText("\xc4\xb0\xc4\x9e\xc3\x9c\xc5\x9e\xc3\x96\xc3\x87 Hydrogen");
        big->setPosition(getWidth() / 2, getHeight() - 140);
        big->attachTo(_content);
        big->addTween(Actor::TweenScale(3.0f), 2000, -1, true);
    }
};
