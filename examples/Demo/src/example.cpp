#include "oxygine-framework.h"

#include "test.h"
#include "demo_shaders.h"
#include "TestPerf.h"
#include "TestTweens.h"
#include "TestDrag.h"
#include "TestManageRes.h"
#include "TestRender2Texture.h"
#include "TestText.h"
#include "TestTextureFormat.h"
#include "TestTexel2Pixel.h"
#include "TestSliding.h"
#include "TestProgressBar.h"
#include "TestBox9Sprite.h"
#include "TestClipRect.h"
#include "TestUserShader.h"
#include "TestMask.h"
#include "TestPolygon.h"
#include "TestInputText.h"
#include "TestAlphaHitTest.h"
#include "TestCounter.h"
#include "TestTweenText.h"
#include "TestTweenShine.h"
#include "TestTouches.h"
#include "TestColorFont.h"
#include "TestSignedDistanceFont.h"
#include "TestTweenPostProcessing.h"
#include "TestEdges.h"
#include "TestTrueTypeFont.h"
#include "TestCamera.h"
#include "TestTiled.h"
#include "TestSound.h"
#include "TestAtlasJson.h"


using namespace oxygine;


//This contains our resources
//In a real project you would have more than one Resources declaration.
//It is important on mobile devices with limited memory and you would load/unload them
Resources resources;

//#define MULTIWINDOW 1

#if MULTIWINDOW
spStage stage2;
#endif


class TestActor: public Test
{
public:

    TestActor()
    {



        _x = 90;//getStage()->getWidth()/2.0f;
        _y = 80;


        addButton("tweens", "Tweens");
        addButton("text", "Text");
        addButton("progress_bar", "Progress Bar");
        addButton("drag", "Drag and Drop with Test Intersections");
        addButton("drag2", "Drag and Drop2");
        addButton("hittest", "Alpha Hit Test");
        addButton("perf", "Performance");
        addButton("manage_res", "Manage Resources");
        addButton("texture_format", "Textures Format");
        addButton("r2t", "Render to Texture");
        addButton("t2p", "Texel to Pixel");
        addButton("edges", "Edges");
        addButton("touches", "Touches");
        addButton("sliding", "Sliding Actor");
        addButton("box9sprite", "Box9 Sprite");
        addButton("cliprect", "ClipRect Actor");
        addButton("usershader", "Extended UberShader");
        addButton("multicolorfont", "Outer Font Color");
        addButton("sdf", "Signed Distance Field Font");
        addButton("mask", "Mask");
        addButton("polygon", "Polygon");
        addButton("inputtext", "Input Text");
        addButton("openbrowser", "Open Browser");

        addButton("tweenpp", "Post Processing Tweens");

        _color = Color::Red;
        _txtColor = Color::White;

        _y = 5;
        _x += 200;
        addButton("counter", "Counter");
        addButton("tweentext", "Tween Text");
        addButton("tweenshine", "Tween Shine");
        addButton("mtz", "MultiTouch Camera/Zoom");
        addButton("tiled", "Tiled Map Editor");
        addButton("ttfont", "TrueType Font");
        addButton("sound", "Sound");
        addButton("atlasjson", "Aseprite/TexturePacker");

        //clicked("tiled");
    }

    void showTest(spActor actor)
    {
        spStage stage = getStage();
#if MULTIWINDOW
        stage = stage2;
#else
        setVisible(false);
#endif
        stage->addChild(actor);
    }

    void clicked(string id)
    {
        if (id == "perf") showTest(new PerfTest);
        if (id == "tweens") showTest(new TweensTest);
        if (id == "drag") showTest(new DragTest);
        if (id == "drag2") showTest(new Drag2Test);
        if (id == "hittest") showTest(new TestAlphaHitTest);
        if (id == "manage_res") showTest(new ManageResTest);
        if (id == "r2t") showTest(new TestRender2Texture);
        if (id == "text") showTest(new TestText);
        if (id == "progress_bar") showTest(new TestProgressBar);
        if (id == "texture_format") showTest(new TestTextureFormat);
        if (id == "sliding") showTest(new TestSliding);
        if (id == "t2p") showTest(new TestTexel2Pixel);
        if (id == "touches") showTest(new TestTouches);
        if (id == "box9sprite") showTest(new TestBox9Sprite);
        if (id == "cliprect") showTest(new TestClipRect);
        if (id == "usershader") showTest(new TestUserShader);
        if (id == "mask") showTest(new TestMask);
        if (id == "polygon") showTest(new TestPolygon);
        if (id == "inputtext") showTest(new TestInputText);
        if (id == "counter") showTest(new TestCounter);
        if (id == "tweentext") showTest(new TestTweenText);
        if (id == "tweenshine") showTest(new TestTweenShine);
        if (id == "multicolorfont") showTest(new TestColorFont);
        if (id == "sdf") showTest(new TestSignedDistanceFont);
        if (id == "tweenpp") showTest(new TestTweenPostProcessing);
        if (id == "edges") showTest(new TestEdges);
        if (id == "ttfont") showTest(new TestTrueTypeFont);
        if (id == "mtz") showTest(new TestCamera);
        if (id == "tiled") showTest(new TestTiled);
        if (id == "sound") showTest(new TestSound);
        if (id == "atlasjson") showTest(new TestAtlasJson);
        if (id == "openbrowser")
        {
            core::execute("http://oxygine.org/");
            setVisible(true);
        }
    }
};

void example_preinit()
{
}


void example_init()
{
    // the demo's own shader programs, compiled by tools/compile_shaders.py from shaders/
    ShaderProgram::addShaders(demo_shaders, demo_shaders_count);

    Test::init();

    //Load resources in xml file
    resources.loadFile("res.json");


    Test::instance = new TestActor;
    Test::instance->attachTo(getStage());



#if MULTIWINDOW
    SDL_Window* window2 = SDL_CreateWindow("Second Oxygine Window", (int)getStage()->getWidth(), (int)getStage()->getHeight(), SDL_WINDOW_OPENGL);
    stage2 = new Stage(false);
    stage2->setSize(getStage()->getSize());
    stage2->associateWithWindow(window2);
#endif
}

void example_update()
{
#if MULTIWINDOW
    stage2->update();
    SDL_Window* wnd = stage2->getAssociatedWindow();
    if (core::beginRendering(wnd))
    {
        Color clearColor(32, 32, 32, 255);
        Rect viewport(Point(0, 0), core::getDisplaySize());
        //render all actors. Actor::render would be called also for all children
        stage2->render(clearColor, viewport);

        core::swapDisplayBuffers(wnd);
    }
#endif
}

void example_destroy()
{
    resources.free();
    Test::free();
}