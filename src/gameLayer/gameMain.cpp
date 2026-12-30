#include <raylib.h>
#include "gameMain.h"
#include <gameMap.h>
#include <structure.h>
#include <saveMap.h>
#include <iostream>
#include <fstream>
#include <asserts.h>
#include <assetManager.h>
#include <helpers.h>
#include <imgui.h>
#include <rlImGui.h>
#include <../ImGui_Theme/BlackDevil.h>
#include <physics.h>
#include <entities/slime.h>
#include <entityIdHolder.h>
#include <entity.h>
#include <entities/droppedItem.h>
#include <player.h>
#include "items.h"
#include "settings.h"
#include "audio.h"
#include "drawBackground.h"
#include "randomStuff.h"

struct GameData {
	GameMap gameMap;
	Camera2D camera;
	DrawBackground background;

	int creativeSelectedBlock = Block::air; // currently selected block

	// These are map points where we select an item on the map
	Vector2 selectionStart = {};
	Vector2 selectionEnd = {};
	Structure copyStructure;

	char saveName[100] = {};

	Player player;
	EntityHolder entities;

} gameData;

AssetManager assetManager;

static float CAMERA_SPEED = 50;

bool isShowImgui = false;

void spawnSlime(Vector2 position) {
	Slime slime;
	slime.physics.teleport(position);
	auto id = gameData.entities.idHolder.getEntityIdAndIncrement();
	gameData.entities.entities[id] = std::make_unique<Slime>(slime);
}

void spawnDroppedItem(Vector2 position, int type) {
	DroppedItem droppedItem;
	droppedItem.teleport(position);
	droppedItem.itemType = type;
	auto id = gameData.entities.idHolder.getEntityIdAndIncrement();
	gameData.entities.entities[id] = (std::make_unique<DroppedItem>(droppedItem));
}

bool initGame()
{
	Audio::init();
	assetManager.loadAll();
	loadSettings();

	const int mapWidth = 600;
	const int mapHeight = 300;
	gameData.gameMap.create(mapWidth, mapHeight);

#pragma region 2nd background position
	std::ranlux24_base rng(std::random_device{}());

	int desertStart = getRandomInt(rng, 100, mapWidth - 100);
	int desertEnd = desertStart + 100 + getRandomInt(rng, 0, 100);
	if (desertEnd > mapWidth) { desertEnd = mapWidth; }

	gameData.gameMap.desertStart = desertStart;
	gameData.gameMap.desertEnd = desertEnd;

#pragma endregion
	
#pragma region Placed Tiles
	gameData.gameMap.getBlockUnsafe(0, 0).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(19, 125).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(20, 125).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(21, 125).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(22, 125).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(23, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(24, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(25, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(26, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(27, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(28, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(29, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(30, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(31, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(32, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(33, 126).type = Block::dirt;
	gameData.gameMap.getBlockUnsafe(34, 126).type = Block::dirt;
	for (int i = 35; i < 500; i++) {
		gameData.gameMap.getBlockUnsafe(i, 126).type = Block::dirt;
	}

	gameData.gameMap.getBlockUnsafe(1, 1).type = Block::grass;
	gameData.gameMap.getBlockUnsafe(2, 2).type = Block::blueRubyBlock;
	gameData.gameMap.getBlockUnsafe(3, 3).type = Block::door;
	gameData.gameMap.getBlockUnsafe(4, 4).type = Block::platform;
#pragma endregion

	gameData.camera.target = { 20.f, 120.f }; // world-space center of view
	gameData.camera.rotation = 0.f; // no rotation
	gameData.camera.zoom = 100.f; // no zoom

	gameData.player.teleport({ 20,100 });
	gameData.player.physics.transform.w = 0.9f;
	gameData.player.physics.transform.h = 1.8f;

	spawnSlime({ 22, 100 });

	return true;
}

bool updateGame()
{
	Audio::update();
	updateSettings();

	float deltaTime = GetFrameTime();
	if (deltaTime > 1.f / 5) { deltaTime = 1.f / 5; } // limit deltaTime to a maximum of 1/5 seconds (200ms) to avoid large jumps

	gameData.camera.offset = { GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f }; // center of the screen

	ClearBackground({ 75, 75, 150, 255 }); // clear the screen with a dark green color

	if (IsKeyPressed(KEY_F10)) {
		isShowImgui = !isShowImgui;
	}

#pragma region camera movement
	//if (IsKeyDown(KEY_LEFT)) { gameData.camera.target.x -= 7.f * deltaTime; }
	//if (IsKeyDown(KEY_RIGHT)) { gameData.camera.target.x += 7.f * deltaTime; }
	//if (IsKeyDown(KEY_UP)) { gameData.camera.target.y -= 7.f * deltaTime; }
	//if (IsKeyDown(KEY_DOWN)) { gameData.camera.target.y += 7.f * deltaTime; }
#pragma endregion

#pragma region player movement

	static float CAMERA_SPEED = 10;
	static bool creative = false;

	{
		bool moving = 0;
		bool falling = 0;

		if (IsKeyDown(KEY_LEFT)) {
			gameData.player.physics.transform.pos.x -= CAMERA_SPEED * deltaTime;
			moving = true;
			gameData.player.animations.movingLeft = true;
		}

		if (IsKeyDown(KEY_RIGHT)) { 
			gameData.player.physics.transform.pos.x += CAMERA_SPEED * deltaTime;
			moving = true;
			gameData.player.animations.movingLeft = false;
		}

		if (creative) {

			if (IsKeyDown(KEY_UP)) { gameData.player.physics.transform.pos.y -= CAMERA_SPEED * deltaTime; moving = true; }
			if (IsKeyDown(KEY_DOWN)) { gameData.player.physics.transform.pos.y += CAMERA_SPEED * deltaTime; moving = true; }
		}

		if (IsKeyDown(KEY_SPACE)) { gameData.player.physics.jump(12); }

		if (gameData.player.physics.downTouch) {
			falling = 0;
		}
		else {
			falling = 1;
		}

		if (falling) {
			gameData.player.animations.setAnimation(2);
		}
		else if (moving) {
			gameData.player.animations.setAnimation(1);
		}
		else {
			gameData.player.animations.setAnimation(0);
		}

		gameData.player.animations.update(deltaTime, 0.08, 7);
	}

#pragma endregion

#pragma region entities

	auto updateEntityPhysics = [&](auto &entity, bool applyGravity = true) {
		if (applyGravity) { entity.physics.applyGravity(); }

		entity.physics.updateForces(deltaTime);
		entity.physics.resolveConstraints(gameData.gameMap);
			//gameData.player.checkCollisionOnce(gameData.player.transform.pos, gameData.gameMap);
		entity.physics.updateFinal();

		};

	updateEntityPhysics(gameData.player, !creative);

	gameData.camera.target = gameData.player.physics.transform.pos;

	// clamp camera
	{
		float zoom = gameData.camera.zoom;

		float screenWidth = GetScreenWidth();
		float screenHeight = GetScreenHeight();

		// half of the visible area (adjusted for zoom)
		float halfViewWidth = (screenWidth * 0.5f) / zoom;
		float halfViewHeight = (screenHeight * 0.5f) / zoom;

		float minX = halfViewWidth;
		float maxX = gameData.gameMap.w - halfViewWidth;
		float minY = halfViewHeight;
		float maxY = gameData.gameMap.h - halfViewHeight;

		// if we zoom out a lot and the map (maxX) is smaller than the view (minX), we set the camera to the center of the world
		// In this way we avoid too much empty space at the left.
		if (maxX < minX) {
			gameData.camera.target.x = gameData.gameMap.w * 0.5f;
		}
		else {
			// if camera.target.x (the player) is less the minX, set it to minX.
			// if camera.target.x (the player) is more than maxX, set it to maxX.
			gameData.camera.target.x = Clamp(gameData.camera.target.x, minX, maxX); 
		}
		if (maxY < minY) {
			gameData.camera.target.y = gameData.gameMap.h * 0.5f;
		}
		else {
			// if camera.target.y (the player) is less the minY, set it to minY.
			// if camera.target.y (the player) is more than maxY, set it to maxY.
			gameData.camera.target.y = Clamp(gameData.camera.target.y, minY, maxY); 
		}
	}

	std::ranlux24_base rng(std::random_device{}());
	
	// update all entities

	for (auto it = gameData.entities.entities.begin(); it != gameData.entities.entities.end();) {

		EntityUpdateData updateData{
			gameData.player.getPosition(),
			rng,
			gameData.entities,
			it->first
		};

		bool shouldKill = false;

		// if the update() returns 0 or entity life <- 0 then erase the item in the next if (which by its turn will return the next iterator)
		if (!it->second->update(deltaTime, updateData) || it->second->life <= 0) { 
			shouldKill = true;
		}

		if (shouldKill) {
			// erase returns the next valid iterator
			it = gameData.entities.entities.erase(it);
		}
		else {
			// physics
			updateEntityPhysics(*it->second);

			++it;
		}
	}

#pragma endregion

	Vector2 worldPos = GetScreenToWorld2D(GetMousePosition(), gameData.camera);
	int blockX = (int)floor(worldPos.x);
	int blockY = (int)floor(worldPos.y);

	// make sure we cannot select an inexisting block
	if (gameData.creativeSelectedBlock < 0) { gameData.creativeSelectedBlock = 0; }
	if (gameData.creativeSelectedBlock >= Block::BLOCKS_COUNT) { gameData.creativeSelectedBlock = Block::BLOCKS_COUNT - 1; }

	levelDesignInput(blockX, blockY);

	// set and draw the background
#pragma region background
	{
		int backgroundType = DrawBackground::forest;

		if (gameData.player.getPosition().x > gameData.gameMap.desertStart &&
			gameData.player.getPosition().x < gameData.gameMap.desertEnd
			) 
		{
			backgroundType = DrawBackground::desert;
		}

		if (gameData.player.getPosition().y > 130) {
			backgroundType = DrawBackground::cave;
		}

		gameData.background.setBackground(backgroundType);

		gameData.background.draw(deltaTime, assetManager, gameData.camera,
			{ (float)gameData.gameMap.w, (float)gameData.gameMap.h });
	}
#pragma endregion
	BeginMode2D(gameData.camera);

	for (int y = 0; y < gameData.gameMap.h; y++) {
		for (int x = 0; x < gameData.gameMap.w; x++) {
			auto &b = gameData.gameMap.getBlockUnsafe(x, y);

			if (b.type != Block::air) {
				DrawTexturePro(
					assetManager.textures,
					getTextureAtlas(b.type, 0, 32, 32), //source
					{ (float)x, (float)y, 1, 1 }, //destination
					{ 0,0 }, //origin of block, where it will start drawing from - top left corner
					0.f, // rotation
					WHITE // tint
				);
			}
		}
	}

	// draw selected block (we draw it after the map so that it is displayed on top)
	if (gameData.creativeSelectedBlock > 0) {
		DrawTexturePro(
			assetManager.textures,
			getTextureAtlas(gameData.creativeSelectedBlock, 0, 32, 32),
			{ (float)blockX, (float)blockY,1,1 },
			{ 0,0 },
			0.f,
			WHITE
		);
	}
	else {

		DrawTexturePro(
			assetManager.frame,
			{0,0,(float)assetManager.frame.width, (float)assetManager.frame.height},
			{(float)blockX, (float)blockY,1,1},
			{0,0},
			0.f,
			WHITE
		);
	}

	if (isShowImgui) {
		
		Rectangle rect;
		rect.x = gameData.selectionStart.x;
		rect.y = gameData.selectionStart.y;

		rect.width = gameData.selectionEnd.x - gameData.selectionStart.x;
		rect.height = gameData.selectionEnd.y - gameData.selectionStart.y;

		rect.width++;
		rect.height++;

		DrawRectangleLinesEx(rect, 0.1, { 20, 101, 250, 145 });
	}

	Transform2D test;
	test.pos = { 20.5, 120.5 };
	test.w = 1;
	test.h = 1;

	Transform2D test2;
	test2.pos = worldPos;
	test2.w = 1;
	test2.h = 1;

	if (test.intersectTransform(test2)) {
		DrawRectangleLinesEx(test.getAABB(), 0.1, GREEN);
		DrawRectangleLinesEx(test2.getAABB(), 0.1, GREEN);
	}
	else {
		DrawRectangleLinesEx(test.getAABB(), 0.1, BLUE);
		DrawRectangleLinesEx(test2.getAABB(), 0.1, RED);
	}

	//if (test.intersectPoint(worldPos)) {
	//	DrawRectangleLinesEx(test.getAABB(), 0.1, GREEN);
	//}
	//else {
	//	DrawRectangleLinesEx(test.getAABB(), 0.1, BLUE);
	//}

	for (auto &e : gameData.entities.entities) {
		e.second->render(assetManager);
	}

#pragma region draw Player
	
	Transform2D playerSprite = gameData.player.physics.transform;
	playerSprite.w = 1;
	playerSprite.h = 2;

	// move the sprite so that the bottom of the sprite matches the bottom of the collider
	playerSprite.pos.y -= (playerSprite.h - gameData.player.physics.transform.h) / 2;

	//DrawTexturePro(
	//	assetManager.player,
	//	{0,0, (float)assetManager.player.width, (float)assetManager.player.height},
	//	playerSprite.getAABB(), // dest
	//	{0,0}, // origin (top-left corner)
	//	0.0f, // rotation
	//	WHITE // tint
	//);

	gameData.player.render(assetManager);
	
	// draw the outline to see what the real collider is
	DrawRectangleLinesEx(gameData.player.physics.transform.getAABB(), 0.1, { 20, 101, 250, 120 });

#pragma endregion

	
	EndMode2D();

	showImgui(isShowImgui, creative);

	DrawFPS(10, 10);

	return true;
}

void levelDesignInput(int blockX, int blockY)
{
	if (isShowImgui) {
		if (IsKeyPressed(KEY_ONE)) { gameData.selectionStart = Vector2{ float(blockX), float(blockY) }; }
		if (IsKeyPressed(KEY_TWO)) { gameData.selectionEnd = Vector2{ float(blockX), float(blockY) }; }
		if(IsKeyPressed(KEY_THREE)) {
			gameData.copyStructure.pasteIntoMap(gameData.gameMap, Vector2{ float(blockX), float(blockY) });
		}

		// Make sure the start is smaller than the end
		if (gameData.selectionStart.x > gameData.selectionEnd.x) {
			std::swap(gameData.selectionStart.x, gameData.selectionEnd.x);
		}
		if (gameData.selectionStart.y > gameData.selectionEnd.y) {
			std::swap(gameData.selectionStart.y, gameData.selectionEnd.y);
		}
	}

	if (!isShowImgui) {

		if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
			auto b = gameData.gameMap.getBlockSafe(blockX, blockY);
			if (b) {
				//*b = {};
				spawnDroppedItem({ (float)blockX + 0.5f, (float)blockY + 0.5f }, b->type);
			}
			*b = {};

		}

		if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
			auto b = gameData.gameMap.getBlockSafe(blockX, blockY);
			if (b) {
				b->type = gameData.creativeSelectedBlock;
			}
		}
	}
	else if (IsKeyDown(KEY_LEFT_CONTROL) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
			auto b = gameData.gameMap.getBlockSafe(blockX, blockY);
			if (b) {
				gameData.creativeSelectedBlock = b->type;
			}
		}
}

void showImgui(bool isShowImgui, bool &creative)
{
	if (isShowImgui) {
		ImGui::Begin("Game Control");

		ImGui::SliderFloat("Camera zoom:", &gameData.camera.zoom, 1, 150);
		ImGui::SliderFloat("Camera speed", &CAMERA_SPEED, 5, 30);
		//std::cout << "creative:" << creative;
		ImGui::Checkbox("Creative:", &creative);

		if(ImGui::Button("Hurt a slime")) {
			for (auto &e : gameData.entities.entities) {
				if (e.second->getEntityType() == EntityType_Slime) {
					e.second->life -= 3;
					break;
				}
			}
		}

		if (ImGui::Button("Spawn Slime")) {
			spawnSlime({ 22, 100 });
		}

		if (ImGui::Button("Copy")) {
			gameData.copyStructure.copyFromMap(gameData.gameMap,
				gameData.selectionStart, gameData.selectionEnd);
		}

		ImGui::InputText("File Name", gameData.saveName, sizeof(gameData.saveName));

		if (ImGui::Button("Save to File")) {
			std::string path = RESOURCES_PATH "structures/";
			path += gameData.saveName;
			path += ".bin";

			saveBlockDataToFile(gameData.copyStructure.mapData,
				gameData.copyStructure.w, gameData.copyStructure.h,
				path.c_str());
		}

		if (ImGui::Button("Load from File")) {
			std::string path = RESOURCES_PATH "structures/";
			path += gameData.saveName;
			path += ".bin";

			loadBlockDataFromFile(gameData.copyStructure.mapData,
				gameData.copyStructure.w, gameData.copyStructure.h,
				path.c_str());
		}

		ImGui::Separator();

		ImGui::SliderFloat("master volume", &getSettings().masterVolume, 0, 1);
		ImGui::SliderFloat("sound volume", &getSettings().soundsVolume, 0, 1);
		ImGui::SliderFloat("music volume", &getSettings().musicVolume, 0, 1);

		if (ImGui::Button("Save Settings")) {
			saveSettings();
		}

		if (ImGui::Button("Load Settings")) {
			loadSettings();
		}

		if (ImGui::Button("Play sound")) {
			Audio::playSound(Audio::placeBlock);
		}

		if (ImGui::Button("Play music forest")) {
			Audio::playMusic(Audio::musicForest);
		}

		if (ImGui::Button("Play music desert")) {
			Audio::playMusic(Audio::musicDesert);
		}


		ImGui::Separator();

		for (int i = 0; i < Block::BLOCKS_COUNT; i++) {
			auto atlas = getTextureAtlas(i, 0, 32, 32);
			atlas.x /= assetManager.textures.width;
			atlas.width /= assetManager.textures.width;
			atlas.y /= assetManager.textures.height;
			atlas.height /= assetManager.textures.height;
	
			ImGui::PushID(i);
			ImTextureID tex = (ImTextureID)(intptr_t)assetManager.textures.id;

			if (ImGui::ImageButton(tex, { 35,35 }, { atlas.x, atlas.y }, { atlas.x + atlas.width, atlas.y + atlas.height })) {
				gameData.creativeSelectedBlock = i;
			}

			ImGui::PopID();
			if (i % 10 != 0) {
				ImGui::SameLine();
			}
		}

		ImGui::InputInt("Select Block", &gameData.creativeSelectedBlock);

		ImGui::End();
	}
}

void closeGame()
{
	std::cout << "\n\nCLOSED!!!!!!!!!\n\n";

	std::ofstream f(RESOURCES_PATH "f.txt");
	f << "\nCLOSED\n";
	f.close();
}
