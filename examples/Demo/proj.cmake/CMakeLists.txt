cmake_minimum_required(VERSION 3.24)
project (Demo)

# the engine, unless a parent project (the engine with HYDROGEN_BUILD_EXAMPLES) has it already
if (NOT TARGET hydrogen-engine)
	add_subdirectory(../../../ hydrogen-engine)
endif()

hydrogen_add_app(Demo ../src/Counter.cpp ../src/example.cpp ../src/main.cpp ../src/test.cpp ../src/demo_data.cpp ../src/demo_shaders.cpp  ../src/Counter.h ../src/TestAlphaHitTest.h ../src/TestBox9Sprite.h ../src/TestCamera.h ../src/TestClipRect.h ../src/TestColorFont.h ../src/TestCounter.h ../src/TestDrag.h ../src/TestEdges.h ../src/TestInputText.h ../src/TestManageRes.h ../src/TestMask.h ../src/TestPerf.h ../src/TestPolygon.h ../src/TestProgressBar.h ../src/TestRender2Texture.h ../src/TestSignedDistanceFont.h ../src/TestSliding.h ../src/TestTexel2Pixel.h ../src/TestText.h ../src/TestTextureFormat.h ../src/TestSound.h ../src/TestAtlasJson.h ../src/TestTiled.h ../src/TestTouches.h ../src/TestTrueTypeFont.h ../src/TestTweenPostProcessing.h ../src/TestTweenShine.h ../src/TestTweenText.h ../src/TestTweens.h ../src/TestUserShader.h ../src/demo_data.h ../src/demo_shaders.h ../src/example.h ../src/test.h )
