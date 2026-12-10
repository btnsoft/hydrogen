#pragma once
#ifndef HYDROGEN_FRAMEWORK
#define HYDROGEN_FRAMEWORK
//hydrogen single include

//
#include "hydrogen/hydrogen-include.h"
#include "hydrogen/actor/Actor.h"
#include "hydrogen/AnimationFrame.h"
#include "hydrogen/actor/Box9Sprite.h"
#include "hydrogen/actor/Button.h"
#include "hydrogen/actor/ClipRectActor.h"
#include "hydrogen/Clock.h"
#include "hydrogen/actor/ColorRectSprite.h"
#include "hydrogen/actor/DebugActor.h"
#include "hydrogen/Draggable.h"
#include "hydrogen/Event.h"
#include "hydrogen/EventDispatcher.h"
#include "hydrogen/Font.h"
#include "hydrogen/initActor.h"
#include "hydrogen/Input.h"
#include "hydrogen/InputText.h"
#include "hydrogen/Image.h"
#include "hydrogen/ThreadLoader.h"
#include "hydrogen/PointerState.h"
#include "hydrogen/actor/ProgressBar.h"
#include "hydrogen/RenderState.h"
#include "hydrogen/actor/Stage.h"
#include "hydrogen/actor/SlidingActor.h"
#include "hydrogen/actor/Sprite.h"
#include "hydrogen/actor/MaskedSprite.h"
#include "hydrogen/actor/TextField.h"
#include "hydrogen/TextStyle.h"
#include "hydrogen/tween/Tween.h"
#include "hydrogen/tween/TweenQueue.h"
#include "hydrogen/TouchEvent.h"
#include "hydrogen/KeyEvent.h"
#include "hydrogen/UpdateState.h"
#include "hydrogen/VisualStyle.h"
#include "hydrogen/STDRenderer.h"
#include "hydrogen/key.h"
#include "hydrogen/actor/Polygon.h"
#include "hydrogen/tween/TweenOutline.h"
#include "hydrogen/tween/TweenGlow.h"
#include "hydrogen/tween/TweenAlphaFade.h"
#include "hydrogen/Material.h"
#include "hydrogen/MaterialCache.h"

//closure/
#include "hydrogen/closure/closure.h"
//#include "hydrogen/closure/closure_impl.h"

//core/
#include "hydrogen/core/file.h"
#include "hydrogen/core/ImageData.h"
#include "hydrogen/core/ImageDataOperations.h"
#include "hydrogen/core/intrusive_ptr.h"
#include "hydrogen/core/log.h"
#include "hydrogen/core/Mutex.h"
#include "hydrogen/core/NativeTexture.h"
#include "hydrogen/core/Object.h"
#include "hydrogen/core/hydrogen.h"
#include "hydrogen/core/hy_debug.h"
#include "hydrogen/core/pixel.h"
#include "hydrogen/core/ref_counter.h"
#include "hydrogen/core/Renderer.h"
#include "hydrogen/core/ShaderProgram.h"
#include "hydrogen/core/Texture.h"
#include "hydrogen/core/vertex.h"
#include "hydrogen/core/VertexDeclaration.h"
#include "hydrogen/core/VideoDriver.h"
#include "hydrogen/core/STDFileSystem.h"
#include "hydrogen/core/UberShaderProgram.h"

//core/gpu/
#include "hydrogen/core/ShaderProgram.h"
#include "hydrogen/core/gpu/NativeTextureGPU.h"
#include "hydrogen/core/gpu/VideoDriverGPU.h"

//dev_tools/
//#include "hydrogen/dev_tools/DeveloperMenu.h"
//#include "hydrogen/dev_tools/TexturesInspector.h"
//#include "hydrogen/dev_tools/TreeInspector.h"
//#include "hydrogen/dev_tools/TreeInspectorLine.h"
//#include "hydrogen/dev_tools/TreeInspectorPage.h"
//#include "hydrogen/dev_tools/TreeInspectorPreview.h"

//math/
#include "hydrogen/math/AffineTransform.h"
#include "hydrogen/math/Color.h"
#include "hydrogen/math/Matrix.h"
#include "hydrogen/math/Random.h"
#include "hydrogen/math/Rect.h"
#include "hydrogen/math/ScalarMath.h"
#include "hydrogen/math/Vector2.h"
#include "hydrogen/math/Vector3.h"
#include "hydrogen/math/Vector4.h"

//json/
#include "hydrogen/json/JsonValue.h"

//res/
#include "hydrogen/res/CreateResourceContext.h"
#include "hydrogen/res/ResAnim.h"
#include "hydrogen/res/ResAtlas.h"
#include "hydrogen/res/ResBuffer.h"
#include "hydrogen/res/ResFont.h"
#include "hydrogen/res/ResFontBM.h"
#include "hydrogen/res/Resource.h"
#include "hydrogen/res/Resources.h"
#include "hydrogen/res/SingleResAnim.h"

//sound/
#include "hydrogen/sound/ResSound.h"
#include "hydrogen/sound/Sound.h"

//text_utils/
#include "hydrogen/text_utils/Aligner.h"
#include "hydrogen/text_utils/Node.h"
#include "hydrogen/text_utils/TextBuilder.h"

//tree_inspector/

//tree_inspector/internal/

//utils/
#include "hydrogen/utils/AtlasBuilder.h"
#include "hydrogen/utils/ImageUtils.h"
#include "hydrogen/utils/intrusive_list.h"
#include "hydrogen/utils/stringUtils.h"

//winnie_alloc/
//#include "hydrogen/winnie_alloc/system_alloc.h"
//#include "hydrogen/winnie_alloc/winnie_alloc.h"
//#include "hydrogen/winnie_alloc/winnie_alloc_config.h"

#ifdef OUT
#undef OUT
#endif

#endif
