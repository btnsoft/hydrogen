#include "Stage.h"
#include "../Clock.h"
#include "../RenderState.h"
#include "../STDRenderDelegate.h"
#include "../core/hydrogen.h"
#include "../math/Rect.h"
#include <algorithm>
#include <sstream>

#include <SDL3/SDL_video.h>

namespace hydrogen
{
    spStage Stage::instance;

    Stage::Stage(bool autoReset) : _statUpdate(0), _clipOuter(false), _viewport(0, 0, 0, 0), _designSize(0, 0), _policy(ResolutionPolicy::None) //, _active(true)
    {
        spClock clock = new Clock();
        setClock(clock);
        setName("Stage");

        // OpenGL ES lost its textures when a mobile app went to the background, so autoReset freed and
        // reloaded every GPU resource. Metal and Vulkan keep them: autoReset is accepted and ignored.
        (void)autoReset;
        _stage = this;

        _window = 0;
    }

    void Stage::associateWithWindow(SDL_Window* wnd)
    {
        _window = wnd;
        SDL_SetPointerProperty(SDL_GetWindowProperties(wnd), "hydrogen.stage", this);
        addRef();
    }

    SDL_Window* Stage::getAssociatedWindow() const
    {
        if (_window)
            return _window;
        return core::getWindow();
    }

    Stage* Stage::getStageFromWindow(SDL_Window* wnd)
    {
        void* data = SDL_GetPointerProperty(SDL_GetWindowProperties(wnd), "hydrogen.stage", 0);
        return (Stage*)data;
    }


    Stage::~Stage()
    {

    }

    void Stage::onDeactivate(Event*)
    {
        //_active = false;
        core::reset();
    }

    void Stage::onActivate(Event*)
    {
        core::restore();
        //_active = true;
    }

    std::string Stage::dump(const dumpOptions& opt) const
    {
        std::stringstream st;

        st << "{Stage}\n";
        //st << " displaySize=(" << _realDisplaySize.x << "," << _realDisplaySize.y << ")";
        st << Actor::dump(opt);

        return st.str();
    }

    Rect    Stage::calcCenteredViewport(const Point& displaySize, const Point& gameSize)
    {
        float width = (float)displaySize.x;
        float height = (float)displaySize.y;

        float scaleFactorX = width / gameSize.x;
        float scaleFactorY = height / gameSize.y;

        float scaleFactor = scaleFactorX < scaleFactorY ? scaleFactorX : scaleFactorY;
        Vector2 size = gameSize * scaleFactor;

        Vector2 free = displaySize.cast<Vector2>() - size;

        return Rect((free / 2).cast<Point>(), size.cast<Point>());
    }

    void Stage::init(const Point& displaySize, const Point& gameSize)
    {
        _designSize = gameSize;
        _policy = ResolutionPolicy::ShowAll;
        applyDesignResolution(displaySize);
    }

    void Stage::setDesignResolution(const Point& size, ResolutionPolicy policy)
    {
        _designSize = size;
        _policy = policy;
        applyDesignResolution(core::getDisplaySize());
    }

    void Stage::applyDesignResolution(const Point& displaySize)
    {
        Vector2 display = displaySize.cast<Vector2>();
        if (_policy == ResolutionPolicy::None || _designSize.x <= 0 || _designSize.y <= 0)
        {
            setScale(1.0f);
            setPosition(0, 0);
            setSize(display);
            _viewport = Rect(Point(0, 0), displaySize);
            _clipOuter = false;
            return;
        }

        Vector2 design = _designSize.cast<Vector2>();
        Vector2 scale(display.x / design.x, display.y / design.y);
        Vector2 size = design;
        switch (_policy)
        {
            case ResolutionPolicy::ShowAll:
                scale.x = scale.y = std::min(scale.x, scale.y);
                break;
            case ResolutionPolicy::NoBorder:
                scale.x = scale.y = std::max(scale.x, scale.y);
                break;
            case ResolutionPolicy::FixedHeight:
                scale.x = scale.y;
                size.x = display.x / scale.x;
                break;
            case ResolutionPolicy::FixedWidth:
                scale.y = scale.x;
                size.y = display.y / scale.y;
                break;
            default:
                break;
        }

        Vector2 covered(size.x * scale.x, size.y * scale.y);
        Vector2 offset = (display - covered) / 2;
        setSize(size);
        setScale(scale);
        setPosition(offset);

        // with ShowAll nothing is drawn on the bars, whatever is placed outside the design size
        _clipOuter = _policy == ResolutionPolicy::ShowAll;
        _viewport = Rect(offset.cast<Point>(), covered.cast<Point>());
    }

    bool Stage::isOn(const Vector2& localPosition, float localScale)
    {
        return true;
    }


    RectF Stage::getDestRect() const
    {
//        HY_ASSERT(0);
        Vector2 s = getSize() + getPosition();
        return RectF(-getPosition(), s);
    }

    void Stage::render(const Color* clearColor, const Rect& viewport, const Matrix& view, const Matrix& proj)
    {

        IVideoDriver* driver = IVideoDriver::instance;
        driver->setViewport(viewport);

        if (clearColor)
            driver->clear(*clearColor);

        Matrix vp = view * proj;
        STDRenderer::instance->setViewProj(vp);

        RenderState rs;
        Point ds = core::getDisplaySize();


        RectF clip(0.0f, 0.0f, (float)ds.x, (float)ds.y);
        rs.clip = &clip;

        if (_clipOuter)
        {
            driver->setScissorRect(&_viewport);
            clip = _viewport.cast<RectF>();
        }

        Actor::render(rs);
        STDRenderer::getCurrent()->flush();

        Material::null->apply();
    }

    void Stage::render(const Color& clearColor, const Rect& viewport)
    {
        //initialize projection and view matrix
        Matrix proj;
        Matrix::orthoLH(proj, (float)viewport.getWidth(), (float)viewport.getHeight(), 0.2f, 10000);
        Matrix view = makeViewMatrix(viewport.getWidth(), viewport.getHeight());
        render(&clearColor, viewport, view, proj);
    }

    void Stage::cleanup()
    {
    }

    void Stage::update()
    {
        timeMS t = getTimeMS();
        UpdateState us;
        Actor::update(us);

        _statUpdate = getTimeMS() - t;
    }
}