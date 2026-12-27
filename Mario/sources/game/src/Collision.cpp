/*
 * Collision.c
 *
 *  Created on: 3 paz 2026
 *      Author: tomasz
 */

#include "Collision.h"

#include <stddef.h>

#include "GameTypes.h"
#include "GameState.h"
#include "Geometry.h"
#include "Level.h"
#include "BoardAssert.h"
#include "BoardFunctions.h"
#include "ObjectsManager.h"


//----------------
// PRIVATE MACROS
//----------------
// Minimal overlap length (in pixels) along the touching edge for a bump to count
#define COLLISION_THRESHOLD_VERTICAL	(3)
#define COLLISION_THRESHOLD_HORIZONTAL	(1)


//----------------
// PRIVATE FUNCTION PROTOTYPES
//----------------
static void COLLISION_Calculate(CollisionState_t* coll, const GameContext_t* ctx);
static void COLLISION_Player_FGObject_DetectBumpSide(const ForegroundObject_t* obj, const Rect_t* bumpRect, BumpSideEnum* bumpSide);
static void COLLISION_Player_Enemy_DetectBumpSide(const EnemyState_t* enemy, const Rect_t* bumpRect, BumpSideEnum* bumpSide);
static void COLLISION_Resolve(GameContext_t* ctx);
static void COLLISION_Player_Floor(PlayerState_t* player, const GameContext_t* ctx);
static void COLLISION_Player_Enemy_Handle(PlayerState_t* player, EnemyState_t* enemy, BumpSideEnum bumpSide, GameStateMachine_t* sm);
static void COLLISION_Player_PickupFGObject_Handle(ForegroundObject_t* obj, GameStateMachine_t* sm);
static void COLLISION_Player_SolidFGObject_Handle(PlayerState_t* player, const ForegroundObject_t* obj, BumpSideEnum bumpSide);
static void COLLISION_Player_SolidFGObject_SideEffect(ForegroundObject_t* obj, PlayerState_t* player, BumpSideEnum bumpSide, ObjectsManager_t* mgr);
static void COLLISION_Enemy_FGObject(EnemyState_t* actor, ForegroundObject_t* obj, const Bump_t* bump);
static void COLLISION_Enemy_Floor(EnemyState_t* actor, const GameContext_t* ctx);
static void COLLISION_FGObject_FGObject(ForegroundObject_t* actor, ForegroundObject_t* obj, const Bump_t* bump);
static void COLLISION_FGObject_Floor(ForegroundObject_t* actor, const GameContext_t* ctx);
static bool COLLISION_IsPickupFGObject(GameObjectIDEnum id);


//----------------
// PUBLIC FUNCTIONS
//----------------
void COLLISION_Update(GameContext_t* ctx)
{
	BOARD_ASSERT(ctx != NULL);

	COLLISION_Calculate(&ctx->collision, ctx);

	COLLISION_Resolve(ctx);
}


//----------------
// PRIVATE FUNCTIONS
//----------------
static void COLLISION_Calculate(CollisionState_t* coll, const GameContext_t* ctx)
{
	coll->size = 0;
	fast_memset(&coll->bumps, 0, sizeof(coll->bumps));

	const Rect_t* levelBounds = NULL;
	int ret = LEVEL_GetLevelBoundaries(&levelBounds);
	BOARD_ASSERT(ret == 0 && levelBounds != NULL);

	Rect_t playerRect;
	playerRect.p1.x = ctx->player.currMapPos.x + ctx->player.asset.BBox.p1.x;
	playerRect.p1.y = ctx->player.currMapPos.y + ctx->player.asset.BBox.p1.y;
	playerRect.p2.x = ctx->player.currMapPos.x + ctx->player.asset.BBox.p2.x;
	playerRect.p2.y = ctx->player.currMapPos.y + ctx->player.asset.BBox.p2.y;

	Rect_t floorRect;
	floorRect.p1.x = 0;
	floorRect.p1.y = 0;
	floorRect.p2.x = levelBounds->p2.x;
	floorRect.p2.y = ctx->map.floorYLevel;

	// Player bumps floor
	Rect_t bumpRect = {};
	RECT_GetIntersection(&playerRect, &floorRect, &bumpRect);

	if (RECT_IsTouchOrOverlap(&bumpRect)) {
		if (coll->size < COLLISIONS_SIZE) {
			coll->bumps[coll->size].bumpID = PLAYER_BUMP_FLOOR;
			coll->bumps[coll->size].actor1 = (GameObjectRef_t){ ctx->player.id, 0 };
			coll->bumps[coll->size].actor2 = (GameObjectRef_t){};
			coll->bumps[coll->size].bumpRect = bumpRect;
			coll->size++;
		}
	}

	// Player bumps foreground objects
	for (int i = 0; i < ctx->activefgObjects; i++)
	{
		int indexLUT = ctx->fgObjectsLUT[i];
		if (!ctx->IsFGObjectActive[indexLUT]) continue;

		const ForegroundObject_t* fgObject = &ctx->fgObjects[indexLUT];
		if (!fgObject->currFlags.IsAlive) continue;
		if (!(fgObject->assetFlags & COLL_ANY_ENABLED) && !COLLISION_IsPickupFGObject(fgObject->id)) continue;

		Rect_t objRect;
		objRect.p1.x = fgObject->currMapPos.x + fgObject->asset.BBox.p1.x;
		objRect.p1.y = fgObject->currMapPos.y + fgObject->asset.BBox.p1.y;
		objRect.p2.x = fgObject->currMapPos.x + fgObject->asset.BBox.p2.x;
		objRect.p2.y = fgObject->currMapPos.y + fgObject->asset.BBox.p2.y;

		Rect_t bumpRect = {};
		RECT_GetIntersection(&playerRect, &objRect, &bumpRect);

		if (RECT_IsTouchOrOverlap(&bumpRect)) {
			if (coll->size < COLLISIONS_SIZE) {
				Bump_t* bump = &coll->bumps[coll->size];
				bump->bumpID = PLAYER_BUMP_FG_OBJECT;
				bump->actor1 = (GameObjectRef_t){ ctx->player.id, 0 };
				bump->actor2 = (GameObjectRef_t){ fgObject->id, indexLUT };
				bump->bumpRect = bumpRect;
				COLLISION_Player_FGObject_DetectBumpSide(fgObject, &bumpRect, &bump->bumpSide);
				coll->size++;
			}
		}
	}

	// Player bumps enemies
	// Smaller bbox :)
	Rect_t playerRectAgainstEnemy = playerRect;
	playerRectAgainstEnemy.p1.x += 5;
	playerRectAgainstEnemy.p2.x -= 5;
	playerRectAgainstEnemy.p1.y += 5;
	playerRectAgainstEnemy.p2.y -= 5;

	for (int i = 0; i < ctx->enemies.activeEnemies; i++)
	{
		int indexLUT = ctx->enemies.enemiesLUT[i];
		if (!ctx->enemies.IsEnemyActive[indexLUT]) continue;

		const EnemyState_t* enemy = &ctx->enemies.pool[indexLUT];
		if (!enemy->currFlags.IsAlive) continue;

		Rect_t enemyRect;
		enemyRect.p1.x = enemy->currMapPos.x + enemy->asset.BBox.p1.x;
		enemyRect.p1.y = enemy->currMapPos.y + enemy->asset.BBox.p1.y;
		enemyRect.p2.x = enemy->currMapPos.x + enemy->asset.BBox.p2.x;
		enemyRect.p2.y = enemy->currMapPos.y + enemy->asset.BBox.p2.y;

		Rect_t bumpRect = {};
		RECT_GetIntersection(&playerRectAgainstEnemy, &enemyRect, &bumpRect);

		if (RECT_IsTouchOrOverlap(&bumpRect)) {
			if (coll->size < COLLISIONS_SIZE) {
				Bump_t* bump = &coll->bumps[coll->size];
				bump->bumpID = PLAYER_BUMP_ENEMY;
				bump->actor1 = (GameObjectRef_t){ ctx->player.id, 0 };
				bump->actor2 = (GameObjectRef_t){ enemy->id, indexLUT };
				bump->bumpRect = bumpRect;
				COLLISION_Player_Enemy_DetectBumpSide(enemy, &bumpRect, &bump->bumpSide);
				coll->size++;
			}
		}
	}

	// Foreground objects bump floor or other foreground objects
	for (int i = 0; i < ctx->activefgObjects; i++)
	{
		int indexLUT = ctx->fgObjectsLUT[i];

		if (!ctx->IsFGObjectActive[indexLUT]) {
			continue;
		}

		const ForegroundObject_t* fgObject = &ctx->fgObjects[indexLUT];

		// Only objects below are allowed to initialize collision
		if (fgObject->id != FG_REWARD_LEVEL_UP_MUSHROOM_OBJECT_ID) {
			continue;
		}

		if (!fgObject->currFlags.IsAlive) {
			continue;
		}

		if (fgObject->physics.type != PHYSICS_VELOCITY) {
			continue;
		}

		Rect_t objRect;
		objRect.p1.x = fgObject->currMapPos.x + fgObject->asset.BBox.p1.x;
		objRect.p1.y = fgObject->currMapPos.y + fgObject->asset.BBox.p1.y;
		objRect.p2.x = fgObject->currMapPos.x + fgObject->asset.BBox.p2.x;
		objRect.p2.y = fgObject->currMapPos.y + fgObject->asset.BBox.p2.y;

		// Foreground object bumps floor
		Rect_t bumpRect = {};
		RECT_GetIntersection(&objRect, &floorRect, &bumpRect);

		if (RECT_IsTouchOrOverlap(&bumpRect)) {
			if (coll->size < COLLISIONS_SIZE) {
				coll->bumps[coll->size].bumpID = FG_OBJECT_BUMP_FLOOR;
				coll->bumps[coll->size].actor1 = (GameObjectRef_t){ fgObject->id, indexLUT };
				coll->bumps[coll->size].actor2 = (GameObjectRef_t){};
				coll->bumps[coll->size].bumpRect = bumpRect;
				coll->size++;
			}
		}

		// Foreground object bumps other foreground objects
		for (int j = 0; j < ctx->activefgObjects; j++)
		{
			if (i == j) {
				continue;
			}

			int indexLUT2 = ctx->fgObjectsLUT[j];

			if (!ctx->IsFGObjectActive[indexLUT2]) {
				continue;
			}

			const ForegroundObject_t* fgObject2 = &ctx->fgObjects[indexLUT2];

			if (!fgObject2->currFlags.IsAlive) {
				continue;
			}

			if (!(fgObject2->assetFlags & COLL_ANY_ENABLED)) {
				continue;
			}

			Rect_t objRect2;
			objRect2.p1.x = fgObject2->currMapPos.x + fgObject2->asset.BBox.p1.x;
			objRect2.p1.y = fgObject2->currMapPos.y + fgObject2->asset.BBox.p1.y;
			objRect2.p2.x = fgObject2->currMapPos.x + fgObject2->asset.BBox.p2.x;
			objRect2.p2.y = fgObject2->currMapPos.y + fgObject2->asset.BBox.p2.y;

			Rect_t bumpRect = {};
			RECT_GetIntersection(&objRect, &objRect2, &bumpRect);

			if (RECT_IsTouchOrOverlap(&bumpRect)) {
				if (coll->size < COLLISIONS_SIZE) {
					coll->bumps[coll->size].bumpID = FG_OBJECT_BUMP_FG_OBJECT;
					coll->bumps[coll->size].actor1 = (GameObjectRef_t){ fgObject->id, indexLUT };
					coll->bumps[coll->size].actor2 = (GameObjectRef_t){ fgObject2->id, indexLUT2 };
					coll->bumps[coll->size].bumpRect = bumpRect;
					coll->size++;
				}
			}
		}
	}

	// Enemies bump floor or other foreground objects
	for (int i = 0; i < ctx->enemies.activeEnemies; i++)
	{
		int indexLUT = ctx->enemies.enemiesLUT[i];
		if (!ctx->enemies.IsEnemyActive[indexLUT]) continue;

		const EnemyState_t* enemy = &ctx->enemies.pool[indexLUT];
		if (!enemy->currFlags.IsAlive) continue;
		if (enemy->physics.type != PHYSICS_VELOCITY) continue;

		Rect_t objRect;
		objRect.p1.x = enemy->currMapPos.x + enemy->asset.BBox.p1.x;
		objRect.p1.y = enemy->currMapPos.y + enemy->asset.BBox.p1.y;
		objRect.p2.x = enemy->currMapPos.x + enemy->asset.BBox.p2.x;
		objRect.p2.y = enemy->currMapPos.y + enemy->asset.BBox.p2.y;

		// Enemy bumps floor
		Rect_t bumpRect = {};
		RECT_GetIntersection(&objRect, &floorRect, &bumpRect);

		if (RECT_IsTouchOrOverlap(&bumpRect)) {
			if (coll->size < COLLISIONS_SIZE) {
				coll->bumps[coll->size].bumpID = ENEMY_BUMP_FLOOR;
				coll->bumps[coll->size].actor1 = (GameObjectRef_t){ enemy->id, indexLUT };
				coll->bumps[coll->size].actor2 = (GameObjectRef_t){};
				coll->bumps[coll->size].bumpRect = bumpRect;
				coll->size++;
			}
		}

		// Enemy bumps other foreground objects
		for (int j = 0; j < ctx->activefgObjects; j++)
		{
			int indexLUT2 = ctx->fgObjectsLUT[j];
			if (!ctx->IsFGObjectActive[indexLUT2]) continue;

			const ForegroundObject_t* fgObject = &ctx->fgObjects[indexLUT2];

			if (!fgObject->currFlags.IsAlive) {
				continue;
			}

			if (!(fgObject->assetFlags & COLL_ANY_ENABLED)) {
				continue;
			}

			Rect_t objRect2;
			objRect2.p1.x = fgObject->currMapPos.x + fgObject->asset.BBox.p1.x;
			objRect2.p1.y = fgObject->currMapPos.y + fgObject->asset.BBox.p1.y;
			objRect2.p2.x = fgObject->currMapPos.x + fgObject->asset.BBox.p2.x;
			objRect2.p2.y = fgObject->currMapPos.y + fgObject->asset.BBox.p2.y;

			Rect_t bumpRect = {};
			RECT_GetIntersection(&objRect, &objRect2, &bumpRect);

			if (RECT_IsTouchOrOverlap(&bumpRect)) {
				if (coll->size < COLLISIONS_SIZE) {
					coll->bumps[coll->size].bumpID = ENEMY_BUMP_FG_OBJECT;
					coll->bumps[coll->size].actor1 = (GameObjectRef_t){ enemy->id, indexLUT };
					coll->bumps[coll->size].actor2 = (GameObjectRef_t){ fgObject->id, indexLUT2 };
					coll->bumps[coll->size].bumpRect = bumpRect;
					coll->size++;
				}
			}
		}
	}
}

// Finds bump side seen from bumped object perspective (i.e. player jumps on top of object then BUMP_SIDE_TOP is set)
static void COLLISION_Player_FGObject_DetectBumpSide(const ForegroundObject_t* obj, const Rect_t* bumpRect, BumpSideEnum* bumpSide)
{
	*bumpSide = BUMP_SIDE_NONE;

	const int bumpLenX = RECT_CalcXLen(bumpRect);
	const int bumpLenY = RECT_CalcYLen(bumpRect);

	// Vertical collision (top/bottom)
	if (bumpLenX >= bumpLenY) {
		if (!(obj->assetFlags & COLL_TOP_ENABLED) && !(obj->assetFlags & COLL_DOWN_ENABLED)) return;
		if (bumpLenX <= COLLISION_THRESHOLD_VERTICAL) return;

		int bumpCenterY = (bumpRect->p1.y + bumpRect->p2.y) / 2;

		// Landing on top of the object
		if (bumpCenterY > obj->BBoxCenter.y) {
			if (obj->assetFlags & COLL_TOP_ENABLED) {
				*bumpSide = BUMP_SIDE_TOP;
			}
		}
		// Bumping from the bottom
		else {
			if (obj->assetFlags & COLL_DOWN_ENABLED) {
				*bumpSide = BUMP_SIDE_BOTTOM;
			}
		}
	}
	// Horizontal collision (left/right)
	else {
		if (!(obj->assetFlags & COLL_LEFT_ENABLED) && !(obj->assetFlags & COLL_RIGHT_ENABLED)) return;
		if (bumpLenY <= COLLISION_THRESHOLD_HORIZONTAL) return;

		int bumpCenterX = (bumpRect->p1.x + bumpRect->p2.x) / 2;

		// Bumping from the right
		if (bumpCenterX > obj->BBoxCenter.x) {
			if (obj->assetFlags & COLL_RIGHT_ENABLED) {
				*bumpSide = BUMP_SIDE_RIGHT;
			}
		}
		// Bumping from the left
		else {
			if (obj->assetFlags & COLL_LEFT_ENABLED) {
				*bumpSide = BUMP_SIDE_LEFT;
			}
		}
	}
}

// Finds bump side seen from bumped object perspective (i.e. player jumps on top of object then BUMP_SIDE_TOP is set)
static void COLLISION_Player_Enemy_DetectBumpSide(const EnemyState_t* enemy, const Rect_t* bumpRect, BumpSideEnum* bumpSide)
{
	*bumpSide = BUMP_SIDE_NONE;

	const int bumpLenX = RECT_CalcXLen(bumpRect);
	const int bumpLenY = RECT_CalcYLen(bumpRect);

	// Vertical collision (top/bottom)
	if (bumpLenX >= bumpLenY) {
		if (!(enemy->assetFlags & COLL_TOP_ENABLED) && !(enemy->assetFlags & COLL_DOWN_ENABLED)) return;
		if (bumpLenX <= COLLISION_THRESHOLD_VERTICAL) return;

		int bumpCenterY = (bumpRect->p1.y + bumpRect->p2.y) / 2;

		// Landing on top of the object
		if (bumpCenterY > enemy->BBoxCenter.y) {
			if (enemy->assetFlags & COLL_TOP_ENABLED) {
				*bumpSide = BUMP_SIDE_TOP;
			}
		}
		// Bumping from the bottom
		else {
			if (enemy->assetFlags & COLL_DOWN_ENABLED) {
				*bumpSide = BUMP_SIDE_BOTTOM;
			}
		}
	}
	// Horizontal collision (left/right)
	else {
		if (!(enemy->assetFlags & COLL_LEFT_ENABLED) && !(enemy->assetFlags & COLL_RIGHT_ENABLED)) return;
		if (bumpLenY <= COLLISION_THRESHOLD_HORIZONTAL) return;

		int bumpCenterX = (bumpRect->p1.x + bumpRect->p2.x) / 2;

		// Bumping from the right
		if (bumpCenterX > enemy->BBoxCenter.x) {
			if (enemy->assetFlags & COLL_RIGHT_ENABLED) {
				*bumpSide = BUMP_SIDE_RIGHT;
			}
		}
		// Bumping from the left
		else {
			if (enemy->assetFlags & COLL_LEFT_ENABLED) {
				*bumpSide = BUMP_SIDE_LEFT;
			}
		}
	}
}

static void COLLISION_Resolve(GameContext_t* ctx)
{
	for (int i = 0; i < ctx->collision.size; i++)
	{
		Bump_t* bump = &ctx->collision.bumps[i];
		switch (bump->bumpID)
		{
		case PLAYER_BUMP_FLOOR:
		{
			COLLISION_Player_Floor(&ctx->player, ctx);
			break;
		}
		case PLAYER_BUMP_ENEMY:
		{
			const GameObjectRef_t* actor = (bump->actor1.id == ctx->player.id) ? &bump->actor2 : &bump->actor1;
			EnemyState_t* enemy = &ctx->enemies.pool[actor->index];

			COLLISION_Player_Enemy_Handle(&ctx->player, enemy, bump->bumpSide, &ctx->stateMachine);
			break;
		}
		case PLAYER_BUMP_FG_OBJECT:
		{
			const GameObjectRef_t* actor = (bump->actor1.id == ctx->player.id) ? &bump->actor2 : &bump->actor1;
			ForegroundObject_t* obj = &ctx->fgObjects[actor->index];

			if (COLLISION_IsPickupFGObject(obj->id)) {
				COLLISION_Player_PickupFGObject_Handle(obj, &ctx->stateMachine);
			} else {
				// Push the player out of the object, then let the object react to the bump
				COLLISION_Player_SolidFGObject_Handle(&ctx->player, obj, bump->bumpSide);
				if (bump->bumpSide != BUMP_SIDE_NONE) {
					COLLISION_Player_SolidFGObject_SideEffect(obj, &ctx->player, bump->bumpSide, &ctx->objectsManager);
				}
			}

			break;
		}
		case FG_OBJECT_BUMP_FG_OBJECT:
		{
			ForegroundObject_t* obj1 = &ctx->fgObjects[bump->actor1.index];
			ForegroundObject_t* obj2 = &ctx->fgObjects[bump->actor2.index];

			COLLISION_FGObject_FGObject(obj1, obj2, bump);
			break;
		}
		case FG_OBJECT_BUMP_FLOOR:
		{
			ForegroundObject_t* obj = &ctx->fgObjects[bump->actor1.index];

			COLLISION_FGObject_Floor(obj, ctx);
			break;
		}
		case ENEMY_BUMP_FG_OBJECT:
		{
			EnemyState_t* enemy = &ctx->enemies.pool[bump->actor1.index];
			ForegroundObject_t* obj = &ctx->fgObjects[bump->actor2.index];

			COLLISION_Enemy_FGObject(enemy, obj, bump);
			break;
		}
		case ENEMY_BUMP_FLOOR:
		{
			EnemyState_t* enemy = &ctx->enemies.pool[bump->actor1.index];

			COLLISION_Enemy_Floor(enemy, ctx);
			break;
		}
		}
	}
}

static void COLLISION_Player_Floor(PlayerState_t* player, const GameContext_t* ctx)
{
	// Land on the floor
	if (!player->IsGrounded) {
		player->IsGrounded = true;
		player->currMapPos.y = ctx->map.floorYLevel;
		player->body.subpixelY = 0.0f;
		player->body.vy = 0.0f;
	}
}

static void COLLISION_Player_Enemy_Handle(PlayerState_t* player, EnemyState_t* enemy, BumpSideEnum bumpSide, GameStateMachine_t* sm)
{
	switch (bumpSide)
	{
	// Land on top of the object
	case BUMP_SIDE_TOP:
	{
		// Player jumps
		player->body.vy = 1.0f;

		// Enemy dies
		enemy->currFlags.IsAlive = false;

		break;
	}
	case BUMP_SIDE_BOTTOM:
	case BUMP_SIDE_LEFT:
	case BUMP_SIDE_RIGHT:
	{
		if (!player->IsImmune) {
			//todotomka wylaczone bo nie dziala za dobrze
			if (0) 
			{
				// GAME_STATE_RaiseEvent(sm, GAME_EVENT_PLAYER_DIED);
			}
		}

		break;
	}
	case BUMP_SIDE_NONE:
		break;
	}
}

static void COLLISION_Player_PickupFGObject_Handle(ForegroundObject_t* obj, GameStateMachine_t* sm)
{
	switch (obj->id)
	{
	case FG_REWARD_LEVEL_UP_MUSHROOM_OBJECT_ID:
	{
		// Remove the mushroom from the world and let the player grow
		obj->currFlags.IsAlive = false;
		GAME_STATE_RaiseEvent(sm, GAME_EVENT_PLAYER_LEVEL_UP);
		break;
	}
	default:
		// Pickup object without a handler: add a missing case for it
		BOARD_ASSERT(false);
		break;
	}
}

static void COLLISION_Player_SolidFGObject_Handle(PlayerState_t* player, const ForegroundObject_t* obj, BumpSideEnum bumpSide)
{
	switch (bumpSide)
	{
	case BUMP_SIDE_TOP:
	{
		// Land on top of the object
		if (!player->IsGrounded) {
			player->IsGrounded = true;
			player->currMapPos.y = obj->currMapPos.y + obj->asset.BBox.p2.y;
			player->body.subpixelY = 0.0f;
			player->body.vy = 0.0f;
		}

		break;
	}
	case BUMP_SIDE_BOTTOM:
	{
		// Bounce down from the bottom of the object
		player->body.vy = -0.5f;
		player->currMapPos.y = obj->currMapPos.y - player->asset.BBox.p2.y;

		break;
	}
	case BUMP_SIDE_LEFT:
	{
		// Stop one pixel away from the object in order to not "glue" to it
		player->body.vx = 0.0f;
		player->body.subpixelX = 0.0f;
		player->currMapPos.x = obj->currMapPos.x - player->asset.BBox.p2.x - 1;

		break;
	}
	case BUMP_SIDE_RIGHT:
	{
		// Stop one pixel away from the object in order to not "glue" to it
		player->body.vx = 0.0f;
		player->body.subpixelX = 0.0f;
		player->currMapPos.x = obj->currMapPos.x + obj->asset.BBox.p2.x + 1;

		break;
	}
	case BUMP_SIDE_NONE:
		break;
	}
}

static void COLLISION_Player_SolidFGObject_SideEffect(ForegroundObject_t* obj, PlayerState_t* player, BumpSideEnum bumpSide, ObjectsManager_t* mgr)
{
	bool prevPlayerHitFGObjectFromBottom = player->JustHitFGObjectFromBottom;

	// Only one bump from the bottom per frame
	if (bumpSide == BUMP_SIDE_BOTTOM && !player->JustHitFGObjectFromBottom) {
		player->JustHitFGObjectFromBottom = true;
		// Code below is very bad, fix pls :(
		obj->assetFlags &= ~FG_SCROLL_RENDER;
	}

	// Bumpable object: mark it as bumped and count the bump, a single-bump object stops being bumpable
	if (obj->assetFlags & BUMPABLE)
	{
		if (bumpSide == BUMP_SIDE_BOTTOM && !prevPlayerHitFGObjectFromBottom)
		{
			obj->currFlags.playerBumpedFromBelow = true;

			if (!(obj->assetFlags & BUMPABLE_MULTIPLE_TIMES)) {
				//todotomka very bad, assetFlags should be const!
				obj->assetFlags &= ~BUMPABLE;
			}
			obj->bumpCounter++;
		}
	}

	// Destroyable object: a big player kills it and its rendered sprite has to be cleared
	if (obj->assetFlags & DESTROYABLE)
	{
		if (bumpSide == BUMP_SIDE_BOTTOM && !prevPlayerHitFGObjectFromBottom)
		{
			bool isPlayerBig = (player->playerLevel == PLAYER_SUPER_MARIO || player->playerLevel == PLAYER_FIRE_MARIO) ? true : false;
			if (isPlayerBig) {
				obj->currFlags.IsAlive = false;
				obj->currFlags.clearRenderedSprite = true;
			}
		}
	}

	// Hidden object: reveal it
	if (obj->assetFlags & HIDDEN)
	{
		if (bumpSide == BUMP_SIDE_BOTTOM && !prevPlayerHitFGObjectFromBottom)
		{
			obj->assetFlags &= ~HIDDEN;
		}
	}

	// Object with a reward: spawn it once, or up to 10 times for an object bumpable multiple times
	if (obj->assetFlags & REWARD_BIT_MASK)
	{
		if (bumpSide == BUMP_SIDE_BOTTOM && !prevPlayerHitFGObjectFromBottom)
		{
			obj->rewardCounter++;
			if (obj->rewardCounter == 1 ||
				((obj->assetFlags & BUMPABLE_MULTIPLE_TIMES) && obj->rewardCounter <= 10))
			{
				ObjectLevelInstance_t rewardToSpawn = {};

				uint32_t rewardType = obj->assetFlags & REWARD_BIT_MASK;
				switch (rewardType)
				{
				case REWARD_SINGLE_COIN: {
					rewardToSpawn.id = FG_REWARD_COIN_OBJECT_ID;
					rewardToSpawn.x = obj->origMapPos.x + (obj->asset.baseAsset.sprite.size.x / 4);
					rewardToSpawn.y = obj->origMapPos.y + obj->asset.baseAsset.sprite.size.y;
					rewardToSpawn.flags = 0;
					break;
				}
				case REWARD_LEVEL_UP: {
					// Offset so mushroom spawns aligned with bumped parent block
					rewardToSpawn.id = FG_REWARD_LEVEL_UP_MUSHROOM_OBJECT_ID;
					rewardToSpawn.x = obj->origMapPos.x;
					rewardToSpawn.y = obj->origMapPos.y + 4;
					rewardToSpawn.flags = 0;
					break;
				}
				default: {
					rewardToSpawn.id = FG_REWARD_COIN_OBJECT_ID;
					rewardToSpawn.x = obj->origMapPos.x + (obj->asset.baseAsset.sprite.size.x / 4);
					rewardToSpawn.y = obj->origMapPos.y + obj->asset.baseAsset.sprite.size.y;
					rewardToSpawn.flags = 0;
					break;
				}
				}

				OBJECTS_MANAGER_OrderSpawn(mgr, &rewardToSpawn);
			}
		}
	}
}

static void COLLISION_Enemy_FGObject(EnemyState_t* actor, ForegroundObject_t* obj, const Bump_t* bump)
{
	const int bumpLenX = RECT_CalcXLen(&bump->bumpRect);
	const int bumpLenY = RECT_CalcYLen(&bump->bumpRect);

	Body_t* actorBody = &actor->physics.engine.body;

	// Vertical collision (top/bottom)
	if (bumpLenX >= bumpLenY) {
		if (!(obj->assetFlags & COLL_TOP_ENABLED) && !(obj->assetFlags & COLL_DOWN_ENABLED)) return;
		if (bumpLenX <= COLLISION_THRESHOLD_VERTICAL) return;

		int bumpCenterY = (bump->bumpRect.p1.y + bump->bumpRect.p2.y) / 2;

		// Landing on top of the object
		if (bumpCenterY > obj->BBoxCenter.y) {
			if (!(obj->assetFlags & COLL_TOP_ENABLED)) return;
			// The object moves up: throw the actor one pixel above it into the air and reverse its direction when it is left of the object center
			if (obj->currMapPos.y > obj->prevMapPos.y) {
				actor->currFlags.IsGrounded = false;
				actor->currMapPos.y = obj->currMapPos.y + obj->asset.BBox.p2.y + 1;
				actorBody->subpixelY = 0.0f;
				actorBody->vy = 0.4f;
				if (actor->currMapPos.x < obj->BBoxCenter.x) {
					actorBody->subpixelX = 0.0f;
					actorBody->vx = -actorBody->vx;
				}
			}
			// Land on top of the object
			else if (!actor->currFlags.IsGrounded) {
				actor->currFlags.IsGrounded = true;
				actor->currMapPos.y = obj->currMapPos.y + obj->asset.BBox.p2.y;
				actorBody->subpixelY = 0.0f;
				actorBody->vy = 0.0f;
			}
		}
		// Bumping from the bottom
		else {
			if (obj->assetFlags & COLL_DOWN_ENABLED) {
				// Bounce down from the bottom of the object
				actorBody->vy = -0.7f;
				actor->currMapPos.y = obj->currMapPos.y - actor->asset.BBox.p2.y;
			}
		}
	}
	// Horizontal collision (left/right)
	else {
		if (!(obj->assetFlags & COLL_LEFT_ENABLED) && !(obj->assetFlags & COLL_RIGHT_ENABLED)) return;
		if (bumpLenY <= COLLISION_THRESHOLD_HORIZONTAL) return;

		int bumpCenterX = (bump->bumpRect.p1.x + bump->bumpRect.p2.x) / 2;

		// Bumping from the right
		if (bumpCenterX > obj->BBoxCenter.x) {
			if (obj->assetFlags & COLL_RIGHT_ENABLED) {
				// Turn back one pixel away from the object in order to not "glue" to it
				actorBody->vx = 0.15f;
				actorBody->subpixelX = 0.0f;
				actor->currMapPos.x = obj->currMapPos.x + obj->asset.BBox.p2.x + 1;
			}
		}
		// Bumping from the left
		else {
			if (obj->assetFlags & COLL_LEFT_ENABLED) {
				// Turn back one pixel away from the object in order to not "glue" to it
				actorBody->vx = -0.15f;
				actorBody->subpixelX = 0.0f;
				actor->currMapPos.x = obj->currMapPos.x - actor->asset.BBox.p2.x - 1;
			}
		}
	}
}

static void COLLISION_Enemy_Floor(EnemyState_t* actor, const GameContext_t* ctx)
{
		// Land on the floor
	if (!actor->currFlags.IsGrounded) {
		actor->currFlags.IsGrounded = true;
		actor->currMapPos.y = ctx->map.floorYLevel;
		actor->physics.engine.body.subpixelY = 0.0f;
		actor->physics.engine.body.vy = 0.0f;
	}
}

static void COLLISION_FGObject_FGObject(ForegroundObject_t* actor, ForegroundObject_t* obj, const Bump_t* bump)
{
	const int bumpLenX = RECT_CalcXLen(&bump->bumpRect);
	const int bumpLenY = RECT_CalcYLen(&bump->bumpRect);

	Body_t* actorBody = &actor->physics.engine.body;

	// Vertical collision (top/bottom)
	if (bumpLenX >= bumpLenY) {
		if (!(obj->assetFlags & COLL_TOP_ENABLED) && !(obj->assetFlags & COLL_DOWN_ENABLED)) return;
		if (bumpLenX <= COLLISION_THRESHOLD_VERTICAL) return;

		int bumpCenterY = (bump->bumpRect.p1.y + bump->bumpRect.p2.y) / 2;

		// Landing on top of the object
		if (bumpCenterY > obj->BBoxCenter.y) {
			if (!(obj->assetFlags & COLL_TOP_ENABLED)) return;
			// The object moves up: throw the actor one pixel above it into the air and reverse its direction when it is left of the object center
			if (obj->currMapPos.y > obj->prevMapPos.y) {
				actor->currFlags.IsGrounded = false;
				actor->currMapPos.y = obj->currMapPos.y + obj->asset.BBox.p2.y + 1;
				actorBody->subpixelY = 0.0f;
				actorBody->vy = 0.4f;
				if (actor->currMapPos.x < obj->BBoxCenter.x) {
					actorBody->subpixelX = 0.0f;
					actorBody->vx = -actorBody->vx;
				}
			}
			// Land on top of the object
			else if (!actor->currFlags.IsGrounded) {
				actor->currFlags.IsGrounded = true;
				actor->currMapPos.y = obj->currMapPos.y + obj->asset.BBox.p2.y;
				actorBody->subpixelY = 0.0f;
				actorBody->vy = 0.0f;
			}
		}
		// Bumping from the bottom
		else {
			if (obj->assetFlags & COLL_DOWN_ENABLED) {
				// Bounce down from the bottom of the object
				actorBody->vy = -0.7f;
				actor->currMapPos.y = obj->currMapPos.y - actor->asset.BBox.p2.y;
			}
		}
	}
	// Horizontal collision (left/right)
	else {
		if (!(obj->assetFlags & COLL_LEFT_ENABLED) && !(obj->assetFlags & COLL_RIGHT_ENABLED)) return;
		if (bumpLenY <= COLLISION_THRESHOLD_HORIZONTAL) return;

		int bumpCenterX = (bump->bumpRect.p1.x + bump->bumpRect.p2.x) / 2;

		// Bumping from the right
		if (bumpCenterX > obj->BBoxCenter.x) {
			if (obj->assetFlags & COLL_RIGHT_ENABLED) {
				// Turn back one pixel away from the object in order to not "glue" to it
				actorBody->vx = 0.3f;
				actorBody->subpixelX = 0.0f;
				actor->currMapPos.x = obj->currMapPos.x + obj->asset.BBox.p2.x + 1;
			}
		}
		// Bumping from the left
		else {
			if (obj->assetFlags & COLL_LEFT_ENABLED) {
				// Turn back one pixel away from the object in order to not "glue" to it
				actorBody->vx = -0.3f;
				actorBody->subpixelX = 0.0f;
				actor->currMapPos.x = obj->currMapPos.x - actor->asset.BBox.p2.x - 1;
			}
		}
	}
}

static void COLLISION_FGObject_Floor(ForegroundObject_t* actor, const GameContext_t* ctx)
{
	// Land on the floor
	if (!actor->currFlags.IsGrounded) {
		actor->currFlags.IsGrounded = true;
		actor->currMapPos.y = ctx->map.floorYLevel;
		actor->physics.engine.body.subpixelY = 0.0f;
		actor->physics.engine.body.vy = 0.0f;
	}
}

static bool COLLISION_IsPickupFGObject(GameObjectIDEnum id)
{
	if (id == FG_REWARD_LEVEL_UP_MUSHROOM_OBJECT_ID) {
		return true;
	}
	return false;
}
