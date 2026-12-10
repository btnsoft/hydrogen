#pragma once
#include "../hydrogen-include.h"
#include "Actor.h"

namespace hydrogen
{
    DECLARE_SMART(Stage, spStage);

    /** How a game made for one size fills screens of other sizes, as in Cocos2d-x.*/
    enum class ResolutionPolicy
    {
        /** Shows the whole design size, as big as it fits; bars fill the rest (letterbox).*/
        ShowAll,
        /** Fills the screen keeping proportions; the edges that don't fit are cut off.*/
        NoBorder,
        /** Stretches the design size to the screen; proportions change.*/
        ExactFit,
        /** The design height fills the screen; the stage gets wider or narrower with the screen.*/
        FixedHeight,
        /** The design width fills the screen; the stage gets taller or shorter with the screen.*/
        FixedWidth,
        /** No scaling: the stage is the size of the screen in pixels.*/
        None,
    };

    class Stage : public Actor
    {
        INHERITED(Actor);
    public:
        enum
        {
            ACTIVATE = sysEventID('S', 'A', 'c'),
            DEACTIVATE = sysEventID('S', 'D', 'c'),
            LOST_CONTEXT = sysEventID('S', 'L', 'C'),
        };

        static spStage instance;
        static Rect calcCenteredViewport(const Point& displaySize, const Point& gameSize);

        Stage(bool autoHandleReset = false);
        ~Stage();

        /** The size the game is made for, and how it is fitted to the screen. Positions, sizes and
        touches are in design units after this; the stage follows when the window changes size.
        getSize() is the visible area in design units (wider than the design size with FixedHeight
        on a wide screen, for example).*/
        void setDesignResolution(const Point& size, ResolutionPolicy policy = ResolutionPolicy::ShowAll);
        const Point& getDesignResolution() const {return _designSize;}
        ResolutionPolicy getResolutionPolicy() const {return _policy;}
        /** Fits the stage to a screen of this size, in pixels. Called when the window changes size.*/
        void applyDesignResolution(const Point& displaySize);
        /** The part of the screen the stage covers, in pixels.*/
        const Rect& getViewport() const {return _viewport;}

        /** Same as setDesignResolution(gameSize, ResolutionPolicy::ShowAll), fitted to displaySize.*/
        void init(const Point& displaySize, const Point& gameSize);

        /**use Scissor test for outer Stage area*/
        void setClipOuterArea(bool clip) {_clipOuter = clip;}
        /**Render all actors*/
        void render(const Color* clearColor, const Rect& viewport, const Matrix& view, const Matrix& proj);
        /**Render all actors, simplified version*/
        void render(const Color& clearColor, const Rect& viewport);

        //const Rect    &getArea();

        /**Updates each children*/
        void update();

        void cleanup();

        RectF getDestRect() const override;


        std::string dump(const dumpOptions& opt) const override;

        void associateWithWindow(SDL_Window* wnd);
        SDL_Window* getAssociatedWindow() const;
        static Stage* getStageFromWindow(SDL_Window* wnd);

    protected:
        void onDeactivate(Event*);
        void onActivate(Event*);

        //bool _active;

        bool isOn(const Vector2& localPosition, float localScale) override;

    protected:

        timeMS _statUpdate;
        bool    _clipOuter;
        Rect    _viewport;
        Point   _designSize;
        ResolutionPolicy _policy;

        SDL_Window* _window;


        friend class DebugActor;
    };

    inline const spStage& getStage() {return Stage::instance;}
}
