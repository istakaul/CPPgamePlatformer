#pragma once

#include <physics.h>
#include <raylib.h>
#include <random>
#include <entityAnimation.h>
#include <entity.h>

struct AssetManager;

struct Slime : public Entity {
	Slime() {
		physics.transform.w = 0.8f;
		physics.transform.h = 0.8f;

		life = getMaxLife();
	}

	EntityAnimation animation;

	Vector2 &getPosition() {
		return physics.transform.pos;
	}

	void render(AssetManager &assetManager) override;

	bool update(float deltaTime, EntityUpdateData entityUpdateData) override;

	int getEntityType() { return EntityType_Slime; }

	float getMaxLife() { return 10; }

	enum {
		STATE_WANDERING = 0,
		STATE_CHASING,
	};

	int currentState = STATE_WANDERING;
	float changeStateTimer = 1;
	float jumpTimer = 5;
	float moveSpeed = 0; // also represent direction (we want to set a direction to constantly move towards while the slime is jumping)
};