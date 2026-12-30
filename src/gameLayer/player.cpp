#include <player.h>
#include <assetManager.h>
#include <helpers.h>

void Player::render(AssetManager &assetManager) {
	
	auto aabb = physics.transform.getAABB();

	//DrawTexturePro(
	//	assetManager.player,
	//	{0,0,(float)assetManager.player.width, (float)assetManager.player.height}, // source
	//	aabb, // dest
	//	{0,0}, // origin (top-left corner)
	//	0.0f, //rotation
	//	WHITE // tint
	//);

	auto textureUV = getTextureAtlas(animations.positionX, animations.positionY, 32, 64, animations.movingLeft);

	DrawTexturePro(
		assetManager.playerBack,
		textureUV,
		aabb,
		{ 0,0 },
		0.0f,
		WHITE
	);

	DrawTexturePro(
		assetManager.playerFeet,
		textureUV,
		aabb,
		{ 0,0 },
		0.0f,
		WHITE
	);

	DrawTexturePro(
		assetManager.playerHead,
		textureUV,
		aabb,
		{ 0,0 },
		0.0f,
		WHITE
	);

	DrawTexturePro(
		assetManager.playerFront,
		textureUV,
		aabb,
		{ 0,0 },
		0.0f,
		WHITE
	);

}

bool Player::update(float deltaTime, EntityUpdateData entityUpdateData) {
	return true;
}