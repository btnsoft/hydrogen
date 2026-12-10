#include "oxygine-framework.h"
#include <SDL3/SDL_main.h>

using namespace oxygine;

// The images, fonts and sounds listed in data/res.json
Resources res;

class Game : public Actor
{
public:
    Game()
    {
        setSize(getStage()->getSize());

        _button = new Sprite;
        _button->setResAnim(res.getResAnim("button"));
        _button->setPosition(getSize() / 2 - _button->getSize() / 2);
        _button->attachTo(this);

        _text = new TextField;
        _text->setStyle(TextStyle(res.getResFont("main")).withColor(Color::White).alignMiddle());
        _text->setPosition(_button->getSize() / 2);
        _text->setText("Click me!");
        _text->attachTo(_button);

        _button->addEventListener(TouchEvent::CLICK, [this](Event*) { clicked(); });
    }

private:
    void clicked()
    {
        _text->setText("Clicked!");
        _button->addTween(Actor::TweenScale(1.1f), 200, 1, true);

        // a sprite that runs across the screen and fades out
        ResAnim* anim = res.getResAnim("anim");
        spSprite runner = new Sprite;
        runner->addTween(Sprite::TweenAnim(anim), 600, -1);
        runner->setPosition(0, getHeight() - anim->getHeight());
        runner->attachTo(this);

        spTweenQueue queue = new TweenQueue;
        queue->add(Actor::TweenX(getWidth() - anim->getWidth()), 2500);
        queue->add(Actor::TweenAlpha(0), 500);
        queue->detachWhenDone();
        runner->addTween(queue);
    }

    spSprite _button;
    spTextField _text;
};

int main(int argc, char* argv[])
{
    core::init_desc desc;
    desc.title = "@NAME@";
    desc.w = 960;
    desc.h = 640;
    core::init(&desc);

    Stage::instance = new Stage();
    // the game is made for 960x640 and scaled to fit any screen; see ResolutionPolicy for the others
    getStage()->setDesignResolution(Point(960, 640), ResolutionPolicy::ShowAll);
    // DebugActor::show();  // fps, draw calls and memory in the corner

    res.loadFile("res.json");
    getStage()->addChild(new Game);

    while (true)
    {
        bool done = core::update();
        getStage()->update();

        if (core::beginRendering())
        {
            getStage()->render(Color(32, 32, 32), Rect(Point(0, 0), core::getDisplaySize()));
            core::swapDisplayBuffers();
        }
        if (done)
            break;
    }

    res.free();
    core::release();
    return 0;
}
