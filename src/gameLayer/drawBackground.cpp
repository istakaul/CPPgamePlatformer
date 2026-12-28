#include "drawBackground.h"
#include "drawBackground.h"
#include <assetManager.h>
#include <raymath.h>
#include <algorithm>

void DrawBackground::draw(float deltaTime, AssetManager &assetManager, Camera2D camera, Vector2 mapSize)
{
	auto drawOneBackground = [&](int type, float parallax, float opacity) {
		Texture bg = assetManager.forestBG;

		switch (type) {
			case forest: bg = assetManager.forestBG; break;
			case desert: bg = assetManager.desertBG; break;
			case snow: bg = assetManager.snowBG; break;
			case cave: bg = assetManager.caveBG; break;
		}

		int screenW = GetScreenWidth();
		int screenH = GetScreenHeight();

		float aspectRatio = (float)bg.width / (float)bg.height;
		float bgScaleScreen = 2.0f;

		// in order to scale at right proportions and not stretch to screen
		// we take the bigger of the dimensions and the multiply it with 2
		// to make the zoom even bigger and give space for the background movement
		float base = std::max(screenW, screenH) * bgScaleScreen;

		// scale background so that it always covers the screen while keeping aspect ratio
		float bgW = base;
		float bgH = base;

		// make sure we keep the right aspect ratio
		if (aspectRatio > 1.0f) {
			// bgW is wider, scale height accordingly
			bgH = bgW / aspectRatio;
		}
		else {
			// bgH is taller, scale width accordingly
			bgW = bgH / aspectRatio;
		}

		// compute the camera ranges meaning the compute the rectangle the camera can go
		// remember that, for example , the camera can't go further to the left and right of where the level starts or ends.
		const float halfViewW = (screenW * 0.5f) / camera.zoom;
		const float halfViewH = (screenH * 0.5f) / camera.zoom;

		const float camMinX = halfViewW;
		const float camMaxX = mapSize.x - halfViewW;
		const float camMinY = halfViewH;
		const float camMaxY = mapSize.y - halfViewH;

		// make sure the camera position is in ranges
		Vector2 camPos = camera.target;
		camPos.x = Clamp(camPos.x, camMinX, camMaxX);
		camPos.y = Clamp(camPos.y, camMinY, camMaxY);

		// compute a number between 0 and 1, representing where the camera is in range
		const float camRangeX = std::max(0.0f, camMaxX - camMinX);
		const float camRangeY = std::max(0.0f, camMaxY - camMinY);

		const float normX = camRangeX > 0.0f ? (camPos.x - camMinX) / camRangeX : 0.0f;
		const float normY = camRangeY > 0.0f ? (camPos.y - camMinY) / camRangeY : 0.0f;

		// how far the bg can move inside the screen (in screen space)
		// we take the background dimensions and the screen dimensions
		// and by subtracting them we see how much room we have to move
		// texture for parallax
		const float maxOffX = bgW - screenW;
		const float maxOffY = bgH - screenH;

		// The idea is this : we start the camera-screen from the upper left corner of the background texture
		// and we compute the offset to move the texture, based on:
		// 1) how far the camera has moved and 2) the parallax strenght
		const float offX = -maxOffX * normX * parallax;
		const float offY = -maxOffY * normY * parallax;

		// Finally we draw it
		Rectangle src = { 0, 0, (float)bg.width, (float)bg.height };
		Rectangle dest = { offX, offY, bgW, bgH };

		DrawTexturePro(bg, src, dest, { 0,0 }, 0.0f, { 255, 255, 255, (unsigned char)(255 * opacity) });
	};

	drawOneBackground(currentBackgroundType, 0.3, 1);

	// if we have a transition draw it on top
	transitionTime -= deltaTime;
	if (transitionTime > 0) {
		float opacity = transitionTime;
		if (opacity > 1) { opacity = 1; }
		drawOneBackground(currentTransitionType, 0.3, opacity);
	}
	
}

void DrawBackground::setBackground(int background)
{
	if (background != currentBackgroundType) {
		
		if (transitionTime <= 0) {
			transitionTime = 1;
			currentTransitionType = currentBackgroundType;
			currentBackgroundType = background;
		}
		else {
			// we wait for the previous transitino to finish first
		}
	}
}
