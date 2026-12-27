/*
 * GameTypes.h
 *
 *  Created on: 30 cze 2026
 *      Author: tomasz
 */

#ifndef SOURCES_INC_GAME_TYPES_H_
#define SOURCES_INC_GAME_TYPES_H_

#include <stdbool.h>

#include "Geometry.h"
#include "RenderEngine.h"
#include "GameDefs.h"


// Systems:
// - Physics.c
// - Input.c
// - Renderer.c
// - Collision.c
// - Level.c
// - Assets.c
// - Settings.c

// Systems V2:
//├── INPUT
//├── PLAYER
//├── ENEMIES
//├── PHYSICS
//├── COLLISION
//├── WORLD
//├── CAMERA
//└── RENDER

#define ENEMY_ID_START					(0x00000001)
#define ENEMY_ID_END					(0x00000FFF)

#define BACKGROUND_OBJECT_ID_START		(0x00001000)
#define BACKGROUND_OBJECT_ID_END		(0x00001FFF)

#define FOREGROUND_OBJECT_ID_START		(0x00002000)
#define FOREGROUND_OBJECT_ID_END		(0x00002FFF)

#define BACKGROUND_REP_OBJECT_ID_START	(0x00003000)
#define BACKGROUND_REP_OBJECT_ID_END	(0x00003FFF)

#define PLAYER_ID_START					(0x00004000)
#define PLAYER_ID_END					(0x00004FFF)


//-----------------------------------------------------------
// REMEMBER! ADD NEW ID TO Level.c ObjRenderPriorities TAB
//-----------------------------------------------------------
typedef enum {
	OBJECT_NOT_USED = -1,

	ENEMY_GOOMBA_ID = ENEMY_ID_START,
	ENEMY_KOOPA_ID,

	BG_JEDYNKA_OBJECT_ID = BACKGROUND_OBJECT_ID_START,
	BG_DWOJKA_OBJECT_ID,
	BG_CHMURKA_OBJECT_ID,
	BG_KRZAK_OBJECT_ID,
	BG_HILL_0_OBJECT_ID,
	BG_HILL_1_OBJECT_ID,
	BG_HILL_2_OBJECT_ID,
	BG_HILL_3_OBJECT_ID,
	BG_HILL_4_OBJECT_ID,

	FG_RURA_OBJECT_ID = FOREGROUND_OBJECT_ID_START,
	FG_BRICKS_OBJECT_ID,
	FG_BLOCK_QMARK_OBJECT_ID,
	FG_RURA_DOL_OBJECT_ID,
	FG_RURA_GORA_OBJECT_ID,
	FG_PYRAMID_BLOCK_OBJECT_ID,
	FG_REWARD_COIN_OBJECT_ID,
    FG_REWARD_LEVEL_UP_MUSHROOM_OBJECT_ID,

	BG_REP_FLOOR_ID = BACKGROUND_REP_OBJECT_ID_START,

	PLAYER_MARIO_ID = PLAYER_ID_START,

} GameObjectIDEnum;


typedef struct {
	Sprite_t sprite;

} BaseAsset_t;

typedef struct {
	GameObjectIDEnum id;
	BaseAsset_t baseAsset;

} BackgroundAsset_t;

typedef struct {
	GameObjectIDEnum id; //< one-time initialized
	BaseAsset_t baseAsset; //< one-time initialized or changing in ANIMATOR

	Rect_t BBox; //< one-time initialized, relative to the left-bottom corner of the sprite

} SimpleAsset_t;

//////////////
// ANIMACJE
//
// ANIMABLEASSET_T TRZYMA WSKAZNIK NA TABLICE WSKAZNIKOW DO BASEASSETOW WE FLASHU I NA ANIMATION_ID
// W FOR SZUKAMY ODPOWIEDNIEGO DO USTAWIENIA ANIMATION_ID
// ANIMATOR STERUJE WYBOREM ANIMATION_ID I PRZY TYM ASSETEM
//

typedef enum {
	MARIO_STANDSTILL_ANIMATION_ID,
	MARIO_RUN_1_ANIMATION_ID,
	MARIO_RUN_2_ANIMATION_ID,
	MARIO_RUN_3_ANIMATION_ID,
	MARIO_DECELERATE_ANIMATION_ID,
	MARIO_JUMP_ANIMATION_ID,

	KOOPA_WALK_1_ANIMATION_ID,
	KOOPA_WALK_2_ANIMATION_ID,
	KOOPA_SHELL_1_ANIMATION_ID,
	KOOPA_SHELL_2_ANIMATION_ID,
	
	FG_BLOCK_QMARK_1_ANIMATION_ID,
	FG_BLOCK_QMARK_2_ANIMATION_ID,

	FG_REWARD_COIN_1_ANIMATION_ID,
	FG_REWARD_COIN_2_ANIMATION_ID,
	FG_REWARD_COIN_3_ANIMATION_ID,
	FG_REWARD_COIN_4_ANIMATION_ID,

} AnimationIDEnum;

typedef struct {
	const BaseAsset_t* baseAsset;
	const AnimationIDEnum animationID;

} BaseAnimationAsset_t;

typedef struct {
	GameObjectIDEnum id;

	int baseAssetsCount;
	const BaseAnimationAsset_t* baseAssets;

	Rect_t BBox; // p1 - offset from (0,0) in sprite

} AnimableAsset_t;

typedef struct {
	GameObjectIDEnum id;
	int		x;
	int		y;
	uint32_t flags;

} ObjectLevelInstance_t;

typedef struct {
	GameObjectIDEnum id;
	int		x;
	int		y;
	int		mulX;
	int		mulY;

} RepObjectLevelPos_t;

typedef struct {
	float		subpixelX;
	float		subpixelY;

	float		vx;
	float		vy;

} Body_t;

typedef struct {
	GameObjectIDEnum id;
	int index;

} GameObjectRef_t;

typedef enum {
	PLAYER_BUMP_ENEMY,
	PLAYER_BUMP_FG_OBJECT,
	PLAYER_BUMP_FLOOR,

	FG_OBJECT_BUMP_FG_OBJECT,
	FG_OBJECT_BUMP_FLOOR,

	ENEMY_BUMP_FG_OBJECT,
	ENEMY_BUMP_FLOOR,

} BumpIDEnum;

typedef enum {
	BUMP_SIDE_NONE = 0,
	BUMP_SIDE_TOP,
	BUMP_SIDE_BOTTOM,
	BUMP_SIDE_LEFT,
	BUMP_SIDE_RIGHT,

} BumpSideEnum;

typedef struct {
	BumpIDEnum bumpID;
	GameObjectRef_t actor1;
	GameObjectRef_t actor2;
	Rect_t bumpRect;
	BumpSideEnum bumpSide;
} Bump_t;

typedef struct {
	int size;
	Bump_t bumps[COLLISIONS_SIZE];

} CollisionState_t;

typedef struct {
	uint32_t durationUS;
	int16_t dy;
	int16_t repeatCount;
} MovementFrameY_t;

typedef struct {
	const MovementFrameY_t* movementFramesY;
	int framesCount;
} MovementFramesY_Asset_t;

typedef struct {
	const MovementFramesY_Asset_t* asset;
	uint32_t elapsedTimeUS;
	int16_t currentIndex;
	int16_t repeatedCounter;
} TimeBasedMovement_t;

typedef union {
	Body_t body;
	TimeBasedMovement_t timeBased;
} PhysicsUnion_t;

typedef enum {
    PHYSICS_VELOCITY,
    PHYSICS_TIME,
} PhysicsEnum;

typedef struct {
    PhysicsUnion_t engine;
    PhysicsEnum type;
} Physics_t;

typedef enum {
	PLAYER_SMALL_MARIO,
	PLAYER_SUPER_MARIO,
	PLAYER_FIRE_MARIO,
} PlayerLevelEnum;

typedef enum {
	PLAYER_ANIMATOR_STANDSTILL,
	PLAYER_ANIMATOR_RUNNING,
	PLAYER_ANIMATOR_DECELERATING,
	PLAYER_ANIMATOR_JUMPING,
	PLAYER_ANIMATOR_DEAD,
} PlayerAnimatorStateEnum;

typedef struct {
	AnimationIDEnum currAnimation;
	PlayerAnimatorStateEnum state;
	uint32_t runAnimationFrameTimeUS;

} PlayerAnimator_t;

typedef struct {
	bool lastMovementDirectionRight;
	bool IsDecelerating;

} PlayerPhysicsFlags_t;

typedef struct {
	GameObjectIDEnum id;

	Point_t		currMapPos;
	Point_t		prevMapPos;
	Point_t		prevSpriteSize;

	Body_t body;
	PlayerPhysicsFlags_t currPhysicsFlags;
	PlayerPhysicsFlags_t prevPhysicsFlags;

	SimpleAsset_t asset;
	const AnimableAsset_t* animableAsset;
	PlayerAnimator_t animator;

	PlayerLevelEnum	playerLevel;
	int lifePoints;

	bool IsImmune;
	bool damageTaken;
	bool IsGrounded;
	bool JustHitFGObjectFromBottom;

} PlayerState_t;

typedef struct {
	bool IsAlive					: 1;
	bool IsOnScreen					: 1;
	bool playerBumpedFromBelow		: 1;
	bool startTimeBasedPhysics		: 1;
	bool physicsOngoing			    : 1;
	bool clearRenderedSprite		: 1;
	bool renderInBackground			: 1;
	bool IsGrounded					: 1;
} EnemyFlags_t;

typedef struct {
	GameObjectIDEnum id;

	Point_t origMapPos;
	Point_t	currMapPos;
	Point_t	prevMapPos;
	Point_t	prevSpriteSize;
	Point_t BBoxCenter;

	Physics_t physics;

	SimpleAsset_t asset;
	const AnimableAsset_t* animableAsset;
	uint32_t assetFlags; // parameters set from map maker
	AnimationIDEnum currAnimation;

	EnemyFlags_t currFlags;
	EnemyFlags_t prevFlags;
} EnemyState_t;

typedef struct {
	GameObjectIDEnum id;

	Point_t mapPos;

	const BackgroundAsset_t* asset;
	uint32_t assetFlags; // parameters set from map maker

} BackgroundObject_t;

typedef struct {
	bool IsAlive					: 1;
	bool playerBumpedFromBelow		: 1;
	bool startTimeBasedPhysics		: 1;
	bool physicsOngoing			    : 1;
	bool clearRenderedSprite		: 1;
	bool renderInBackground			: 1;
	bool IsGrounded					: 1;

} FGObjectFlags_t;

typedef struct {
	GameObjectIDEnum id;

	Point_t origMapPos;
	Point_t currMapPos;
	Point_t prevMapPos;
	Point_t BBoxCenter;

	Physics_t physics;

	SimpleAsset_t asset;
	const AnimableAsset_t* animableAsset;
	uint32_t assetFlags; // treat as const! parameters set from map maker
	AnimationIDEnum currAnimation;
	uint32_t animationFrameTimeUS;

	uint8_t bumpCounter;
    uint8_t rewardCounter;

	FGObjectFlags_t currFlags;
	FGObjectFlags_t prevFlags;

} ForegroundObject_t;

typedef struct {
	GameObjectIDEnum id;

	Point_t mapPos;
	Point_t	mulVector;

	const BackgroundAsset_t* asset;

} BackgroundRepObject_t;

typedef struct {
	int floorYLevel;

} MapState_t;

typedef struct {
	Point_t prevPos;
	Point_t currPos;

	Rect_t screenRect;

} CameraState_t;

typedef struct {
	Rect_t activeWorldRect;

	int objectPoolSize;
	const ObjectLevelInstance_t* objectPool;
	int objectPoolIndex;

	int spawnBufferSize;
	ObjectLevelInstance_t spawnBuffer[OBJECTS_MANAGER_SPAWN_BUFFER_MAX_SIZE];

	// Degradation counters: objects skipped because a fixed-size buffer was full
	uint32_t droppedFGObjects;
	uint32_t droppedEnemies;
	uint32_t droppedBGObjects;
	uint32_t droppedSpawnOrders;

} ObjectsManager_t;

typedef struct {
	uint32_t simulationTimeUS;
	int frameTimeUS;
	float frameTimeS; // same as frameTimeUS only in float and in S

} FrameData_t;

typedef struct {
	FrameData_t frameData;
} InputState_t;

typedef struct {
	Rect_t 	rect;
	int		used;

} DirtyRect_t;

typedef struct {
	int activeEnemies;
	int enemiesLUT[ENEMIES_MAX_SIZE];
	bool IsEnemyActive[ENEMIES_MAX_SIZE];
	EnemyState_t pool[ENEMIES_MAX_SIZE];

} Enemies_t;

typedef struct {
	int LCDOffsetX;

	int activeDirtyRects;
	DirtyRect_t	dirtyRects[DIRTY_RECTS_SIZE];

} RendererState_t;

typedef enum {
	GAME_STATE_PLAYING,
	GAME_STATE_PLAYER_LEVEL_UP,
	GAME_STATE_PLAYER_DYING,
	GAME_STATE_GAME_OVER,

	GAME_STATE_COUNT,
} GameStateEnum;

typedef enum {
	GAME_EVENT_PLAYER_LEVEL_UP,
	GAME_EVENT_PLAYER_DIED,
} GameEventEnum;

typedef struct {
	GameStateEnum state;
	uint32_t timeInStateUS;

	// Events raised during a frame, handled at the start of the next one
	int eventsSize;
	GameEventEnum events[GAME_STATE_EVENTS_MAX_SIZE];

	// Degradation counter: events skipped because the buffer was full
	uint32_t droppedEvents;

} GameStateMachine_t;

#define TIMESTAMPS_SIZE 32

typedef struct {
	uint32_t frameCounter;
	uint32_t printStatsTimer;
	uint32_t startTime[TIMESTAMPS_SIZE]; 
	uint32_t finishTime[TIMESTAMPS_SIZE];
	uint32_t maxTime[TIMESTAMPS_SIZE];
	uint32_t maxFrameTime;
	uint32_t maxTimeSum;
} GameStats_t;

typedef struct {
	// Player position
	// Player physics
	PlayerState_t player;

	ObjectsManager_t objectsManager;

	// Enemies position
	// Enemies physics
	Enemies_t enemies;

	// Current visible world
	// Visible background objects
	// Visible enemies
	// Visible collision objects
	int activebgObjects;
	int bgObjectsLUT[BACKGROUND_OBJECTS_MAX_SIZE];
	bool IsBGObjectActive[BACKGROUND_OBJECTS_MAX_SIZE];
	BackgroundObject_t bgObjects[BACKGROUND_OBJECTS_MAX_SIZE];

	int activefgObjects;
	int fgObjectsLUT[FOREGROUND_OBJECTS_MAX_SIZE];
	// This ActivePool below is always set the next frame.
	// Use for delayed action like clearing sprite on screen.
	bool IsFGObjectActive[FOREGROUND_OBJECTS_MAX_SIZE];
	ForegroundObject_t fgObjects[FOREGROUND_OBJECTS_MAX_SIZE];

	int activebgRepObjects;
	BackgroundRepObject_t bgRepObjects[BACKGROUND_REP_OBJECTS_MAX_SIZE];
	int floorIndex;

	MapState_t map;
	CameraState_t camera;


	InputState_t input;

	GameStateMachine_t stateMachine;

	// Renderer data
	RendererState_t	renderer;

	CollisionState_t collision;

	GameStats_t stats;

	bool firstGameLoop;

} GameContext_t;

typedef struct {
	// Physics settings
	// Controller settings
	// Player BBox settings

} GameSettings_t;



#endif /* SOURCES_INC_GAME_TYPES_H_ */
