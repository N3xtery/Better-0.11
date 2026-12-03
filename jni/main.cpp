#include <dlfcn.h>
#include <memory>
#include "main.h"
#include <sys/mman.h>
#include <vector>
#include <string>
#include <cmath>
#include "../../libs/minIni/jni/minIni.h"
#include <deque>
#include <cstdio>
#include <algorithm>
#include <GLES2/gl2.h>

struct soinfo2 {
	char pad[140];
	uintptr_t base;
};
static soinfo2* handle;

#if defined(__i386__)
#include "../../libs/subhook/subhook.h"
static void ZzHookReplace(void* fun, void* my_fun, void** orig) {
	subhook_t fun_hook = subhook_new(fun, my_fun, SUBHOOK_TRAMPOLINE);
	subhook_install(fun_hook);
	if (orig) *orig = subhook_get_trampoline(fun_hook);
}
#define THUMB_BIT 0
#else
#include "../../libs/HookZz/include/hookzz.h"
#define THUMB_BIT 1
#endif

#if !defined(NINECRAFT)
#include <jni.h>
#include <android/log.h>
#endif

std::unordered_map<std::string, bool> config;
static std::string server_name = "";
static int port = 19132;
static int maxplayers = 5;

struct FullTile {
	uint8_t id;
	uint8_t data;
};

struct Boat {
#if defined(__i386__)
	char pad[0x144];
#else
	char pad[0x148];
#endif
	float paddleStrength[2];
};

struct FoodItem {
	char pad[0x12];
	short id;
};

struct OreFeature {
	char pad[12];
	uint8_t id;
	uint8_t dmg;
};

struct Tile {
	char pad[0x12];
	short id;
	char pad2[0x78];
};

struct ItemInstance {
	short count;
	short dmg;
	Tile* tile;
	char pad[4];
	bool valid;
};

struct Color {
	float red;
	float green;
	float blue;
	float alpha;
};

struct TilePos {
	int x;
	int y;
	int z;
};

struct Level {
	char pad[0xC];
	bool server;
#if defined(__i386__)
	char pad2[2839];
#else
	char pad2[2843];
#endif
	int stopTime;
#if defined(__i386__)
	char pad3[44];
#else
	char pad3[48];
#endif
	void* tileSource;
};

struct Entity {
	char pad[24];
	float x;
	float y;
	float z;
	char pad2[12]; // 36
	void* tileSource; // 48
	char pad3[4];
	Level* level;
	float xPrev; // 60
	float yPrev;
	float zPrev;
	float motionX; // 72
	float motionY;
	float motionZ;
	float rotationYaw; // 84
	float rotationPitch;
	float rotationYawPrev;
	float rotationPitchPrev;
	char pad4[136]; // 100
	std::vector<Entity*> riders; // 236
	char pad5[4]; // 248
	Entity* riding;
	char pad6[4];
	Entity* fishing_hook;
	float fallDistance;
#if defined(__i386__)
	char pad7[32]; // 268
#else
	char pad7[36]; // 268
#endif
	bool inWater; // 304
	char pad17[7];
	bool walkingSound;
	char pad16[8];
	bool unkFlag141;
	char pad15[18];
	float rotationInVehicle; // 340
	float rotationInVehiclePrev;
	float rotationYawHead;
	float rotationYawHeadPrev;
	char pad8[8]; // 356
	int health;
	int lastHealth;
	char pad14[40];
	float walkSpeed;
	char pad9[2624];
	float interpolatorPitch;
	float interpolatorYaw;
	int interpolatorSteps;
	char pad10[145];
	bool isFlying;
	bool allowFlying;
	bool creative;
#if defined(__i386__)
	char pad11[44];
#else
	char pad11[56];
#endif
	void* inventory;
	char pad12[8];
	void* playerChunkSource;
	char pad13[51];
	bool ready;
	char pad18[168];
	void* minecraft;
};
#define ENTITY_TYPE_PLAYER 0x13F

struct FishingBobber {
#if !defined(__i386__)
	char pad[8];
#endif
	char pad2[320];
	int64_t hookedEntityID;
	char pad3[4];
	bool touchedBlock;
	char pad4[35];
	int nibble;
};

struct Vec3 { float a; float b; float c; };

static void mprotectPatch(uintptr_t addr, void* patch, int size, bool flush) {
	uintptr_t targetAddr = handle->base + addr;
	uintptr_t pageStart = targetAddr & ~0xFFF;
	mprotect((void*)pageStart, 0x2000, PROT_READ | PROT_WRITE | PROT_EXEC);
	memcpy((void*)targetAddr, patch, size);
	mprotect((void*)pageStart, 0x2000, PROT_READ | PROT_EXEC);
	if (flush) __builtin___clear_cache((char*)targetAddr, (char*)(targetAddr + size));
}

static bool isFlat = false;
#if defined(__i386__)
static FullTile (*origVillageBiomeBlock)(void*, FullTile*);
static FullTile hookVillageBiomeBlock(void* self, FullTile* in) {
	FullTile out;
	if (isFlat) out = *in;
	else out = origVillageBiomeBlock(self, in);
	if (out.id == 198 && config["gravel_paths"]) out.id = 13;
	return out;
}
#else
static void (*origVillageBiomeBlock)(FullTile*, void*, FullTile*);
static void hookVillageBiomeBlock(FullTile* out, void* self, FullTile* in) {
	if (isFlat) memcpy(out, in, 2);
	else origVillageBiomeBlock(out, self, in);
	if (out->id == 198 && config["gravel_paths"]) out->id = 13;
}
#endif

static void (*origSkinRepo)(void*, void*, void*, void*);
static void hookSkinRepo(void* self, void* gameStore, void* a, void* b) {
	origSkinRepo(self, gameStore, a, b);
	auto skinPacks = (std::vector<void*>*)((char*)self + 0x10);
	skinPacks->erase(skinPacks->begin() + 1, skinPacks->end());
}

static bool (*origShovelUseOn)(void*, void*, void*, int, int, int, signed char, float, float, float);
static bool hookShovelUseOn(void* self, void* item, void* player, int x, int y, int z, signed char face, float fx, float fy, float fz) {
	return false;
}

static float (*origPaddleForce)(Boat*, int);
static float hookPaddleForce(Boat* self, int side) {
	return self->paddleStrength[side] * 0.01375f * 2.25f;
}

static void (*origAddPaddleTime)(void*, int, float);
static void hookAddPaddleTime(void* self, int side, float amount) {
	float visualAmount = amount * 0.55f;
	origAddPaddleTime(self, side, visualAmount);
}

static int16_t (*origZombieDrop)(void*);
static int16_t hookZombieDrop(void* self) {
	return 0;
}

static void* (*origUseFood)(FoodItem*, void*, void*);
static void* hookUseFood(FoodItem* self, void* ii, void* player) {
	if (self->id == 367) return ii;
	return origUseFood(self, ii, player);
}

static void* (*origSetFoodEffect)(FoodItem*, int, int, int, float);
static void* hookSetFoodEffect(FoodItem* self, int a, int b, int c, float d) {
	if (self->id == 365) return self;
	return origSetFoodEffect(self, a, b, c, d);
}

static void* squidPtr;
static void (*origSetAge)(void*, int);
static void hookSetAge(void* self, int age) {
	if (*(void**)self == squidPtr) origSetAge(self, age < 0 ? 0 : age);
	else origSetAge(self, age);
}

static void (*origBiomeDec)(void*, void*, void*, void*, int, std::unique_ptr<OreFeature>&, int, int);
static void hookBiomeDec(void* self, void* tilesrc, void* random, void* tilepos, int a, std::unique_ptr<OreFeature>& feature, int b, int c) {
	OreFeature* f = feature.get();
	if (f->id == 1) f->dmg = 0;
	origBiomeDec(self, tilesrc, random, tilepos, a, feature, b, c);
}

static void (*origAddShapedRecipe)(void*, ItemInstance*, void*, void*, void*);
static void hookAddShapedRecipe(void* self, ItemInstance* output, void* pattern1, void* pattern2, void* ingredients) {
	if (output->valid && output->tile->id == 1 && output->dmg == 3) return;
	origAddShapedRecipe(self, output, pattern1, pattern2, ingredients);
}

static void (*origAddShapedRecipe2)(void*, ItemInstance*, void*, void*);
static void hookAddShapedRecipe2(void* self, ItemInstance* output, void* pattern1, void* ingredients) {
	if (output->valid && output->tile->id == 1 && (output->dmg == 1 || output->dmg == 5)) return;
	origAddShapedRecipe2(self, output, pattern1, ingredients);
}

static bool (*origFixSpawnPos)(Entity*, TilePos*, std::vector<void*> vec);
static bool hookFixSpawnPos(Entity* self, TilePos* tp, std::vector<void*> vec) {
	if (self->ready) return origFixSpawnPos(self, tp, vec);
	tp->y--;
	return true;
}

static std::string* (*getCurLanguage)();
static int (*getItemInstanceId)(ItemInstance*);
static void (*origUpdateResult)(void*, ItemInstance*);
static void (*str_convert)(void*, std::string*);
static void hookUpdateResult(void* self, ItemInstance* ii) {
	origUpdateResult(self, ii);
	ItemInstance* ii_res = (ItemInstance*)((uintptr_t)self + 0xE0);
	int id = getItemInstanceId(ii_res);
	if (!id) return;
	auto langIt = g_descriptions.find(*getCurLanguage());
	if (langIt == g_descriptions.end()) return;
	char strBuf[10];
	if (ii_res->dmg) sprintf(strBuf, "%u:%u", id, ii_res->dmg);
	else sprintf(strBuf, "%u", id);
	auto itemIt = langIt->second.find(std::string(strBuf));
	if (itemIt == langIt->second.end()) return;
	str_convert((void*)((uintptr_t)self + 0xDC), &itemIt->second);
}

static void (*ItemInstanceCons)(void* self, int id, int count, int dmg);
static void (*addFurnaceRecipe)(void* self, int input_id, ItemInstance* ii_output);
static void (*origFurnaceCons)(void*);
static void hookFurnaceCons(void* self) {
	origFurnaceCons(self);
	ItemInstance ii_coal;
	ItemInstanceCons(&ii_coal, 263, 1, 0);
	ItemInstance ii_lapis;
	ItemInstanceCons(&ii_lapis, 351, 1, 4);
	ItemInstance ii_redstone;
	ItemInstanceCons(&ii_redstone, 331, 1, 0);
	addFurnaceRecipe(self, 16, &ii_coal);
	addFurnaceRecipe(self, 21, &ii_lapis);
	addFurnaceRecipe(self, 73, &ii_redstone);
}

static int (*getSeed)(void* self);
static void (*villageCons)(void* self);
static void (*villageDestr)(void* self);
static void (*biomeSourceCons)(void* self, int seed, int gentype);
static void (*tileSourceDestr)(void* self);
static char* villageFeature = nullptr;
static char biomeSource[48] = {0};
static char tileSourceVillageMobs[76] = {0};
static Level* levelPtr = nullptr;
#if defined(__i386__)
typedef struct { void* ptr; } GeneratorResult;
static GeneratorResult (*origCreateGenerator)(Level* self, int type);
static GeneratorResult hookCreateGenerator(Level* self, int type) {
	if (config["save_all_chunks"]) *(bool*)(handle->base + 0x1176310) = false;
#else
	static void (*origCreateGenerator)(void* retPtr, Level* self, int type);
	static void hookCreateGenerator(void* retPtr, Level* self, int type) {
	if (config["save_all_chunks"]) *(bool*)(handle->base + 0xF6BD20) = false;
#endif
	levelPtr = self;
	memset(tileSourceVillageMobs, 0, 76);
	if (type == 2) {
		isFlat = true;

		if (villageFeature) villageDestr(villageFeature);
		villageFeature = (char*)calloc(48, 1);
		villageCons(villageFeature);

		uint32_t seed = getSeed(self);
		memset(biomeSource, 0, 48);
		biomeSourceCons(biomeSource, seed, 2);
	} else isFlat = false;
#if defined(__i386__)
	return origCreateGenerator(self, type);
#else
	origCreateGenerator(retPtr, self, type);
#endif
}

static bool (*origTerrainSave)(void*, int);
static bool hookTerrainSave(void* self, int lastSavedVersion) {
#if defined(__i386__)
	int* lastModifiedVersion = (int*)((char*)self + 0x14F38);
#else
	int* lastModifiedVersion = (int*)((char*)self + 0x14F3C);
#endif
	if (((*lastModifiedVersion < -1000000 && !isFlat) || *lastModifiedVersion >= lastSavedVersion) && *(bool*)((char*)self + 0x24) == false) return true;
	return false;
}

static void (*origChunkSetSaved)(void*);
static void hookChunkSetSaved(void* self) {
	origChunkSetSaved(self);
#if defined(__i386__)
	if (!isFlat && (uintptr_t)__builtin_return_address(0) - handle->base ==  0x17ED6F) *(int*)((char*)self + 0x14F38) = -1000000;
#else
	if (!isFlat && (uintptr_t)__builtin_return_address(0) - handle->base ==  0x17F58D) *(int*)((char*)self + 0x14F3C) = -1000000;
#endif
}

static std::vector<void*> tickedRideables;
static void (*origTickWorld)(void*, void*);
static void hookTickWorld(void* self, void* t) {
	tickedRideables.clear();
	origTickWorld(self, t);
}

static int entityGetType(Entity* entity) {
	void** vtable = *(void***)entity;
	return ((int(*)(Entity*))vtable[0x134 / 4])(entity);
}

static void* minecartPtr;
static void* boatPtr;
static void* serverPlayerPtr;
static void (*origEntityTick)(Entity*, void*);
static void hookEntityTick(Entity* self, void* ts) {
	if (self->riding) return;
	void* vtable = *(void**)self;
	if (vtable == minecartPtr || vtable == boatPtr) {
		for (int i = 0; i < tickedRideables.size(); i++) if (tickedRideables[i] == self) return;
		tickedRideables.push_back(self);
	}
	origEntityTick(self, ts);
	for (int i = 0; i < self->riders.size(); i++) {
		Entity* rider = self->riders[i];
		origEntityTick(rider, ts);
		if (vtable == boatPtr) {
			if (entityGetType(rider) != ENTITY_TYPE_PLAYER) { // limit the head rotation for mobs in a boat
				if (rider->rotationYawHead < rider->rotationInVehicle - 90.0f) rider->rotationYawHead = rider->rotationInVehicle - 90.0f;
				else if (rider->rotationYawHead > rider->rotationInVehicle + 90.0f) rider->rotationYawHead = rider->rotationInVehicle + 90.0f;
			}
		}
	}
}

static void (*updatePlayerSource)(void* self, float* coords, float val);
static void (*origBedUse)(void*, Entity*, int, int, int);
static void hookBedUse(void* self, Entity* player, int x, int y, int z) {
	updatePlayerSource(player->playerChunkSource, &player->x, 3.0f);
	origBedUse(self, player, x, y, z);
}

static Entity* (*getPlayerByGuid)(void* self, void* guid);
static void (*redistributePacket)(void* self, void* packet, void* guid);
static void (*origServerPlayerMoveHandler)(void*, void*, void*);
static void hookServerPlayerMoveHandler(void* self, void* guid, void* packet) {
	Entity* player = getPlayerByGuid(self, guid);
	if (player != nullptr) {
		if (player->riding) {
			float newPitch = *(float*)((char*)packet + 0x24);
			float newYaw = *(float*)((char*)packet + 0x28);
			float newYawHead = *(float*)((char*)packet + 0x2C);

			player->rotationYawHead = newYawHead;
			if (newPitch != player->rotationPitch) {
				player->interpolatorPitch = newPitch;
				player->interpolatorSteps = 3;
			}
			if (*(void**)player->riding != boatPtr && newYaw != player->rotationYaw) {
				player->interpolatorYaw = newYaw;
				player->interpolatorSteps = 3;
			}
			redistributePacket(self, packet, guid);
		} else origServerPlayerMoveHandler(self, guid, packet);
	}
}

static void (*origInterpolatorTick)(void*, Entity*);
static void hookInterpolatorTick(void* self, Entity* entity) {
	void* vtable = *(void**)entity;
	if (vtable == minecartPtr) return;
	if (vtable == serverPlayerPtr && entity->riding) memcpy(self, &entity->x, 12);
	origInterpolatorTick(self, entity);
}

static Entity* (*getPlayerByID)(void* self, uint64_t id, bool flag);
static int (*origClientHandlePlayerMove)(void*, void*, void*);
static int hookClientHandlePlayerMove(void* self, void* guid, void* packet) {
	if (*((char*)packet + 0x30) == 2) {
		void* level = *(void**)((char*)self + 0x20);
		Entity* player = getPlayerByID(level, *(uint64_t*)((char*)packet + 0x10), false);
		if (player) player->rotationYaw = *(float*)((char*)packet + 0x28);
	}
	return origClientHandlePlayerMove(self, guid, packet);
}

struct GlyphQuad {
	float x, y;
	float screenSize;
	float uvSpan;
	float rawU0, rawV0;
	int italic;
	Color color;
};

static std::vector<int32_t>* wideCharVec;
static float wideCyrillicWidths[256] = {6, 6, 7, 6, 6, 6, 4, 4, 6, 8, 8, 7, 6, 6, 6, 6,
	6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 6, 6, 7, 7, 7, 6, 6, 7, 6,
	6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 6, 6, 7, 6,
	6, 6, 6, 6, 6, 6, 2, 4, 6, 8, 8, 6, 6, 6, 6, 6, 8, 6, 7, 7, 7, 7, 6, 6, 8, 8, 6, 6, 8, 8, 6, 6,
	6, 6, 6, 6, 7, 7, 7, 7, 9, 9, 6, 6, 8, 8, 8, 6, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 7, 7, 7, 7, 6, 6,
	6, 6, 7, 7, 6, 6, 7, 7, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 8, 8, 8, 8, 7, 7, 6, 6, 6, 6, 6, 6,
	6, 6, 7, 7, 8, 7, 7, 7, 6, 6, 6, 6, 7, 7, 7, 7, 2, 6, 6, 6, 6, 7, 7, 6, 6, 7, 7, 6, 6, 7, 7, 2,
	6, 6, 6, 6, 8, 8, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
	6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 6, 6};

static bool default_char = false;
static float (*origBuildChar)(void*, std::vector<GlyphQuad>*, int, Color*, bool, float, float, bool);
static float hookBuildChar(void* self, std::vector<GlyphQuad>* quads, int code, Color* color, bool italic, float x, float y, bool thin) {
	if (code == 0x20) return 4.0f;
	GlyphQuad q;
	float advance;

	if ((code >= 0x200) || thin) {
		char* glyphs = *(char**)((char*)self + 0x8A8);
		char thing = *(char*)((char*)glyphs + code) & 0x0F;
		char high = thing >> 4;
		char low  = (thing & 0xF);
		q.rawU0 = (float)((code & 0xF) * 16);
		q.rawV0 = (float)(((code >> 4) & 0xF) * 16);
		advance = (low - high) / 2 + 1;
		default_char = false;
	} else {
		q.rawU0 = (float)((code % 16) * 16);
		q.rawV0 = (float)((code / 16) * 16);
		advance = code < 0x100 ? *(float*)((char*)self + 0x4A8 + code * 4) : wideCyrillicWidths[code - 0x100];
		default_char = true;
	}

	q.x = x;
	q.y = y;
	q.screenSize = 8.0f;
	q.uvSpan = 15.99f;
	q.italic = italic;
	q.color = *color;

	quads->push_back(q);
	return advance;
}

static void (*origAppendGlyph)(void*, float, float, float, float, float);
static void hookAppendGlyph(void* self, float a, float b, float c, float d, float e) {
	uintptr_t addr = (uintptr_t)__builtin_return_address(0) - handle->base;
#if defined(__i386__)
	if (default_char && addr > 0x18BA40 && addr < 0x18BD4D) {
#else
	if (default_char && addr > 0x18878C && addr < 0x18891A) {
#endif
		origAppendGlyph(self, a, b, c, d, e * 0.5f);
	}
	else origAppendGlyph(self, a, b, c, d, e);
}

static int (*origGetCharWidth)(void*, int, bool);
static int hookGetCharWidth(void* self, int code, bool thin) {
	if (code >= 0x400 && code <= 0x4ff && !thin) return wideCyrillicWidths[code - 0x400];
	if (thin) {
		if (code == 32) return 4;
		char* glyphs = *(char**)((char*)self + 0x8A8);
		char thing = *(char*)((char*)glyphs + code) & 0x0F;
		char highNibble = thing >> 4;
		char lowNibble  = (thing & 0xF);
		return (lowNibble - highNibble) / 2 + 1;
	}
	return origGetCharWidth(self, code, thin);
}

static Entity* (*getLocalPlayer)(void* self);
#if defined(__i386__)
static Vec3 (*origGetFisherPosExtrapolated)(Entity*, float);
static Vec3 hookGetFisherPosExtrapolated(Entity* self, float a) {
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x351A0E) {
		self->fishing_hook->walkingSound = false;
		Entity* localPlayer = getLocalPlayer(self->level);
		return origGetFisherPosExtrapolated(localPlayer, a);
	} else origGetFisherPosExtrapolated(self, a);
}
#else
static void (*origGetFisherPosExtrapolated)(void* out, Entity*, float);
static void hookGetFisherPosExtrapolated(void* out, Entity* self, float a) {
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x2A6929) {
		self->fishing_hook->walkingSound = false;
		Entity* localPlayer = getLocalPlayer(self->level);
		origGetFisherPosExtrapolated(out, localPlayer, a);
	} else origGetFisherPosExtrapolated(out, self, a);
}
#endif

static void* fishingHookPtr;
static Entity* (*getFisher)(Entity* self);
static void* villagerPtr;
static int (*getProfession)(Entity* self);
static void (*setProfession)(Entity* self, int profession);
static int (*origEntityAssignData)(void*, void*, Entity*);
static int hookEntityAssignData(void* self, void* a, Entity* entity) {
	int res = origEntityAssignData(self, a, entity);
	void* vtable = *(void**)entity;
	if (vtable == fishingHookPtr) {
		Entity* fisher = getFisher(entity);
		if (fisher) fisher->fishing_hook = entity;
	} else if (vtable == villagerPtr) setProfession(entity, getProfession(entity));
	return res;
}

static const char* new_splashes[] = {"Now supports åäö!", "Jag känner en bot!", "Déjà vu!", "From the streets of Södermalm!", "Cooler than Spock!",
	"Hobo humping slobo babe!", "The Work of Notch!", "Ceci n'est pas une title screen!", "MAP11 has two names!", nullptr, "Not on Steam!", "Verlet integration!", "Play Minecraft, Watch Topgear, Get Pig!"};
static const char* splashes[323];

static void (*origProgressMessage)(void*);
static void hookProgressMessage(void* self) {
#if defined(__i386__)
	int* flag = (int*)(handle->base + 0x1172660);
#else
	int* flag = (int*)(handle->base + 0xF28AE0);
#endif
	if (*flag) {
		*flag = 0;
		for (int i = 0; i < 5; i++) {
		#if defined(__i386__)
			std::string* str = (std::string*)(handle->base + 0x1171BF0 + i * 4);
		#else
			std::string* str = (std::string*)(handle->base + 0xF28AA8 + i * 4);
		#endif
			str->std::string::~string();
		}
	}
	origProgressMessage(self);
}

static int (*origFlatLoadChunk)(void*, void*);
static int hookFlatLoadChunk(void* self, void* chunk) {
	int res = origFlatLoadChunk(self, chunk);
	*(void**)((char*)chunk + 0x28) = self;
	return res;
}

struct ChunkPos {
	int x;
	int z;
};

struct Random {
	uint32_t pad;
	uint32_t seedRaw;
	uint32_t mt[624];
	uint32_t mti;
	bool flag;
};

static void seed_random(Random* rng, uint32_t seed) {
	uint32_t* mt = (uint32_t*)((char*)rng + 0xC);
	mt[0] = seed;

	uint32_t prev = seed;
	for (uint32_t i = 1; i < 624; i++) {
		uint32_t x = prev ^ (prev >> 30);
		uint32_t val = 0x6C078965u * x + i;
		mt[i] = val;
		prev = val;
	}

	*(uint32_t*)((char*)rng + 0x9C4) = 624;
	*(uint8_t*)((char*)rng + 0x9C8) = 0;
	*(uint32_t*)((char*)rng + 0x8) = seed;
}

static void* postProcessingManager;
#if defined(__i386__)
static ChunkPos (*tryLock)(void* self, void* chunkPos);
#else
static void (*tryLock)(void* out, void* self, void* chunkPos);
#endif
static void (*releaseLocked)(void* self, void* chunkPos);
static void* (*getChunk)(void* self, ChunkPos* chunkPos);
static void (*tileSourceCons)(void* self, void* level, void* chunkSource, bool a, bool b);
static int (*largeFeatureApply)(void* self, void* chunkSource, void* chunk, void* biomeSource, Random* rand);
static int (*genRand32)(void* self);

static bool (*origStructurePostProcessMobs)(void*, void*, int, int, Random*);
static bool hookStructurePostProcessMobs(void* self, void* tileSource, int x, int z, Random* rng) {
	return false;
}

static bool (*origStructurePostProcess)(void*, void*, Random*, int, int);
static bool hookStructurePostProcess(void* self, void* tileSource, Random* rng, int x, int z) {
	bool res = origStructurePostProcess(self, tileSource, rng, x, z);
	if (res) {
		if (!*(int*)tileSourceVillageMobs) {
			memcpy(tileSourceVillageMobs, levelPtr->tileSource, 76);
			tileSourceVillageMobs[8] = true;
		}
		origStructurePostProcessMobs(self, tileSourceVillageMobs, x * 16, z * 16, rng);
	}
	return res;
}

static bool hookFlatPostProcess(void* self, void* chunkViewSource) {
	ChunkPos start;
	start.x = *(int*)((char*)chunkViewSource + 0x58) + 1;
	start.z = *(int*)((char*)chunkViewSource + 0x60) + 1;
	void* chunk = getChunk(chunkViewSource, &start);
	ChunkPos pos = *(ChunkPos*)((char*)chunk + 0x1C);

#if defined(__i386__)
	ChunkPos locked = tryLock(postProcessingManager, &pos);
#else
	ChunkPos locked;
	tryLock(&locked, postProcessingManager, &pos);
#endif
	if (locked.x == -2147483648 && locked.z == -2147483648) return false;

	char tileSource[76];
	tileSourceCons(tileSource, levelPtr, chunkViewSource, false, true);

	Random rng;
	largeFeatureApply(villageFeature, self, chunk, biomeSource, &rng);

	memset(&rng, 0, sizeof(rng));
	uint32_t seed = getSeed(levelPtr);
	seed_random(&rng, seed);
	uint32_t a = ((genRand32(&rng) >> 2) << 1) + 1;
	uint32_t b = ((genRand32(&rng) >> 2) << 1) + 1;
	int32_t hash = pos.x * (int32_t)a + pos.z * (int32_t)b;
	uint32_t finalSeed = (uint32_t)(hash ^ (int32_t)seed);
	seed_random(&rng, finalSeed);
	hookStructurePostProcess(villageFeature, tileSource, &rng, pos.x, pos.z);

	tileSourceDestr(tileSource);
	releaseLocked(postProcessingManager, &pos);
	return true;
}

static int (*origGetVillageHeight)(void*, void*, void*);
static int hookGetVillageHeight(void* self, void* tileSource, void* boundingBox) {
	if (isFlat) return 4;
	return origGetVillageHeight(self, tileSource, boundingBox);
}

static bool (*origVillageBiomeAllowed)(void*, int, int, int, void*);
static bool hookVillageBiomeAllowed(void* self, int x, int z, int radius, void* allowed) {
	if (isFlat) return true;
	return origVillageBiomeAllowed(self, x, z, radius, allowed);
}

static int (*origMobCheckDespawn)(void*, Entity*);
static int hookMobCheckDespawn(void* self, Entity* player) {
	if (player && (int)player->y == 130) {
		char player_substitute[0x24];
		memcpy(player_substitute + 0x18, &player->x, 12);
		memcpy(player_substitute + 0x1c, (char*)self + 0x1c, 4);
		return origMobCheckDespawn(self, (Entity*)player_substitute);
	}
	return origMobCheckDespawn(self, player);
}

static int particle_data = 0;
static void (*origParticleInstance)(void*, char, void*, void*, int);
static void hookParticleInstance(void* self, char type, void* vec3, void* vec3_2, int id) {
#if defined(__i386__)
	if (type == 9 && id != particle_data) {
#else
	if (type == 1 && id != particle_data) {
#endif
		auto deq = (std::deque<void*>*)((char*)self + 0x28 * type);
		deq->clear();
		particle_data = id;
	}
	origParticleInstance(self, type, vec3, vec3_2, id);
}

static void (*invLinkItem)(void* self, int one, int two);
static void (*origLinkEmptySlot)(void*, int);
static void hookLinkEmptySlot(void* self, int slot) {
	if (*((char*)self + 0x1c)) invLinkItem(self, slot - 9, slot);
	else origLinkEmptySlot(self, slot);
}

static int (*getItemInstanceMax)(ItemInstance* self);
static void (*origSlotSetItem)(void*, int, ItemInstance*);
static void hookSlotSetItem(void* self, int slot, ItemInstance* ii) {
#if defined(__i386__)
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x32D6AF) ii->count = getItemInstanceMax(ii);
#else
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x28DE6F) ii->count = getItemInstanceMax(ii);
#endif
	origSlotSetItem(self, slot , ii);
}

static void (*origInvSetup)(void*);
static void hookInvSetup(void* self) {
	bool* creative = (bool*)((char*)self + 0x1c);
	if (*creative) {
		std::vector<void*>* items = (std::vector<void*>*)((char*)self + 0x10);
		origInvSetup(self);
		if (config["unrestrained_creative"]) items->resize(45);
		if (config["creative_no_start_items"]) std::fill(items->begin() + 9, items->begin() + 18, nullptr);
	} else origInvSetup(self);
}

static std::vector<ItemInstance>* creativeItems;
static void (*origAddCreativeItems)(void*);
static void hookAddCreativeItems(void* self) {
	void* flint = *(void**)dlsym(handle, "_ZN4Item5flintE");
	*(int*)((char*)flint + 56) = 4;
	ItemInstance ii_temp;
	ItemInstanceCons(&ii_temp, 330, 1, 0);
	creativeItems->insert(creativeItems->begin() + 120, ii_temp); // iron door
	ItemInstanceCons(&ii_temp, 331, 1, 0);
	creativeItems->insert(creativeItems->begin() + 143, ii_temp); // redstone
	const int ids[] = {306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 316, 317, 302, 303, 304, 305, 298, 299, 300, 301};
	for (int i = 19; i >= 0; i--) {
		ItemInstanceCons(&ii_temp, ids[i], 1, 0);
		creativeItems->insert(creativeItems->begin() + 261, ii_temp);
	}
	const int ids2[] = {264, 265, 266, 388, 280, 281, 287, 288, 318, 334, 337, 353, 336, 405, 406, 339, 340, 262, 352};
	for (int i = 18; i >= 0; i--) {
		ItemInstanceCons(&ii_temp, ids2[i], 1, 0);
		creativeItems->insert(creativeItems->begin() + 174, ii_temp);
	}
	ItemInstanceCons(&ii_temp, 263, 1, 1);
	creativeItems->insert(creativeItems->begin() + 174, ii_temp);
	ItemInstanceCons(&ii_temp, 263, 1, 0);
	creativeItems->insert(creativeItems->begin() + 174, ii_temp);
	creativeItems->erase(creativeItems->begin() + 215, creativeItems->begin() + 217);
	creativeItems->erase(creativeItems->begin() + 227, creativeItems->begin() + 229);
	ItemInstanceCons(&ii_temp, 260, 1, 0);
	creativeItems->at(227) = ii_temp;
	const int ids3[] = {367, 282, 297, 319, 320, 365, 366, 363, 364, 360, 391, 392, 393, 457, 459, 357, 400, 378, 341, 289, 348};
	for (int i = 20; i >= 0; i--) {
		ItemInstanceCons(&ii_temp, ids3[i], 1, 0);
		creativeItems->insert(creativeItems->begin() + 234, ii_temp);
	}
	origAddCreativeItems(self);
}

static int (*origMoveLevelData)(void*, void*);
static int hookMoveLevelData(void* self, void* levelData) {
	int res = origMoveLevelData(self, levelData);
	*(int*)((char*)self + 0x2c) = *(int*)((char*)levelData + 0x2c);
	return res;
}

static ItemInstance* (*getContainerItem)(void* self, int slot);
static bool (*origSurvivalInvSelect)(void*, int*);
static bool hookSurvivalInvSelect(void* self, int* slot) {
	bool res = origSurvivalInvSelect(self, slot);
	void* client = *(void**)((char*)self + 0x4c);
#if defined(__i386__)
	Entity* player = *(Entity**)((char*)client + 0x148);
#else
	Entity* player = *(Entity**)((char*)client + 0x14c);
#endif
	void* inventory = player->inventory;
	if (res && *(bool*)((char*)inventory + 0x1c)) {
		int selected_slot = *(int*)((char*)inventory + 0x20);
		ItemInstance slot_ii = *getContainerItem(inventory, *slot);
		ItemInstance* selected_ii = getContainerItem(inventory, selected_slot + 9);
		origSlotSetItem(inventory, *slot, selected_ii);
		origSlotSetItem(inventory, selected_slot + 9, &slot_ii);
		invLinkItem(inventory, selected_slot, selected_slot + 9);
		invLinkItem(inventory, *slot - 9, *slot);
	}
	return res;
}

static int (*getSlimeSize)(void* self);
static int hookSlimeDropLoot(void* self) {
	if (getSlimeSize(self) == 1) return 341;
	return 0;
}

static bool (*isEmptyTile)(void* self, int x, int y, int z);
#if defined(__i386__)
static Tile (*getTile)(void* self, int x, int y, int z);
#else
static void (*getTile)(void* out, void* self, int x, int y, int z);
#endif
static int (*origCarpetCanSurvive)(void*, void*, int, int, int);
static int hookCarpetCanSurvive(void* self, void* tileSource, int x, int y, int z) {
	if (isEmptyTile(tileSource, x, y - 1, z)) {
	#if defined(__i386__)
		Tile tile = getTile(tileSource, x, y, z);
	#else
		Tile tile;
		getTile(&tile, tileSource, x, y, z);
	#endif
		if (*((char*)self + 68) != *(char*)&tile) return false;
	}
	return origCarpetCanSurvive(self, tileSource, x, y, z);
}

static bool (*isEntityChunkLoaded)(void* self, TilePos* tilePos1, TilePos* tilePos2);
static void (*entitySetPos)(Entity* self, void* vec3);
static void (*origInterpolatorLerpTo)(void*, void*, void*, int);
static void hookInterpolatorLerpTo(void* self, void* vec3, void* vec2, int var) {
	Entity* mob;
#if defined(__i386__)
	if (*(void**)((char*)self - 0x178) == boatPtr) mob = (Entity*)((char*)self - 0x178);
	else if (*(void**)((char*)self - 0x148) == minecartPtr) mob = (Entity*)((char*)self - 0x148);
	else mob = (Entity*)((char*)self - 0xBD0);
#else
	if (*(void**)((char*)self - 0x180) == boatPtr) mob = (Entity*)((char*)self - 0x180);
	else if (*(void**)((char*)self - 0x14C) == minecartPtr) mob = (Entity*)((char*)self - 0x14C);
	else mob = (Entity*)((char*)self - 0xBD4);
#endif
	TilePos tilePos1;
	tilePos1.x = *(float*)((char*)mob + 144);
	tilePos1.y = *(float*)((char*)mob + 148);
	tilePos1.z = *(float*)((char*)mob + 152);
	TilePos tilePos2;
	tilePos2.x = *(float*)((char*)mob + 156);
	tilePos2.y = *(float*)((char*)mob + 160);
	tilePos2.z = *(float*)((char*)mob + 164);
	if (isEntityChunkLoaded(mob->tileSource, &tilePos1, &tilePos2)) origInterpolatorLerpTo(self, vec3, vec2, var);
	else entitySetPos(mob, vec3);
}

static char* directionFacing = nullptr;
static int* directionOpposite = nullptr;
static void (*origVillagePlaceBlock)(void*, void*, FullTile*, int, int, int, void*);
static void hookVillagePlaceBlock(void* self, void* tileSource, FullTile* fullTile, int a, int b, int c, void* boundingBox) {
	if (fullTile->id == 61) fullTile->data = directionFacing[directionOpposite[*((char*)self + 0x1c)]];
	origVillagePlaceBlock(self, tileSource, fullTile, a, b, c, boundingBox);
}

static void (*origRenderHand)(void*, Entity*, float);
static void hookRenderHand(void* self, Entity* player, float a) {
	void* model = *(void**)((char*)self + 72);
	*(bool*)((char*)model + 12) = false;
	origRenderHand(self, player, a);
}

static void (*origMobHurt)(Entity*, void*, int);
static void hookMobHurt(Entity* self, void* entDmgSrc, int a) {
	origMobHurt(self, entDmgSrc, a);
	if (self->riding) self->walkSpeed = 0.0f;
}

static void (*origStartRiding)(Entity*, Entity*);
static void hookStartRiding(Entity* self, Entity* vehicle) {
	void* vtable = *(void**)self;
	if (self == vehicle) return;
	if (vtable == boatPtr || vtable == minecartPtr) {
		Entity* vehicle2 = vehicle;
		vehicle = self;
		self = vehicle2;
	}
	self->walkSpeed = 0.0f;
	if (!self->riding || entityGetType(self) == ENTITY_TYPE_PLAYER) origStartRiding(self, vehicle);
}

static void (*origHostMultiplayer)(void*, int, int);
static void hookHostMultiplayer(void* self, int, int) {
	origHostMultiplayer(self, port, maxplayers);
}

static int (*origServerStart)(void*, std::string);
static int hookServerStart(void* self, std::string name) {
	return origServerStart(self, server_name);
}

static void (*origStopRide)(Entity*, bool flag);
static void hookStopRide(Entity* self, bool flag) {
	bool oldFlag = self->unkFlag141;
#if defined(__i386__)
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x2B54A3)
#else
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x23F63D)
#endif
		self->unkFlag141 = true;
	origStopRide(self, flag);
	self->unkFlag141 = oldFlag;
}

static void (*origCheckDmg)(Entity*, float, bool);
static void hookCheckDmg(Entity* self, float yChange, bool onGround) {
	if (*(void**)self == serverPlayerPtr) {
		if (!onGround && yChange < 0.0f && self->fallDistance == 0.0f) self->fallDistance = self->y;
		if (yChange >= 0.0f) onGround = true;
		if (self->fallDistance > 0.0f) for (int i = (int)self->y; i >= (int)(self->y + yChange) - 1 ; i--) {
		#if defined(__i386__)
			Tile tile = getTile(self->tileSource, (int)self->x, i, (int)self->z);
		#else
			Tile tile = {0};
			getTile(&tile, self->tileSource, (int)self->x, i, (int)self->z);
		#endif
			if (*(char*)&tile == 8 || *(char*)&tile == 9 || *(char*)&tile == 65 || *(char*)&tile == 106) self->fallDistance = i;
		}
		if (onGround) {
			if (self->fallDistance > 0.0f) self->fallDistance -= (self->y + yChange + 0.2f);
			if (self->fallDistance < 0.0f) self->fallDistance = 0.0f;
		}
		yChange = 0.0f;
	}
	origCheckDmg(self, yChange, onGround);
}

static void (*origHealMob)(Entity*, int);
static void hookHealMob(Entity* self, int points) {
	if (*((char*)self->level + 0xC) && entityGetType(self) == ENTITY_TYPE_PLAYER) return;
	origHealMob(self, points);
}

static void (*origSetPlayerHealthMp)(Entity*, int);
static void hookSetPlayerHealthMp(Entity* self, int health) {
	if (health > self->health) *(int*)((char*)self + 0xD8) = 11;
	origSetPlayerHealthMp(self, health);
}

static void (*origFishHookInit)(FishingBobber*);
static void hookFishHookInit(FishingBobber* self) {
	self->touchedBlock = false;
	origFishHookInit(self);
}

static int (*origRetrieve)(FishingBobber*);
static int hookRetrieve(FishingBobber* self) {
	if (((Entity*)self)->level->server) {
		int res = 0;
		if (self->nibble) res = 1;
		if (self->touchedBlock) res = 2;
		if (self->hookedEntityID != -1) res = 3;
	}
	return origRetrieve(self);
}

static void (*origFishHookEvent)(FishingBobber*, char);
static void hookFishHookEvent(FishingBobber* self, char type) {
	if (type == 0xD) self->nibble = 1;
	else if (type == 0xF) self->nibble = 0;
	origFishHookEvent(self, type);
}

static void (*broadcastEntityEvent)(Level* self, Entity* entity, char type);
static void (*origFishHookNibble)(FishingBobber*);
static void hookFishHookNibble(FishingBobber* self) {
	int oldNibble = self->nibble;
	origFishHookNibble(self);
	if (oldNibble && !self->nibble) broadcastEntityEvent(((Entity*)self)->level, (Entity*)self, 0xF);
}

struct UpdateBlockPacketData { char pad[0x10]; };
static void (*origClientUpdateBlockPacket)(void*, void*, void*);
static void hookClientUpdateBlockPacket(void* self, void* guid, void* packet) {
	auto vec = (std::vector<UpdateBlockPacketData>*)((char*)packet + 0x10);
	std::reverse(vec->begin(), vec->end());
	origClientUpdateBlockPacket(self, guid, packet);
}

struct PlayerActionPacket {
	void* vtable;
	char pad[12];
	int x;
	int y;
	int z;
	int face;
	int action;
#if !defined(__i386__)
	char pad2[4];
#endif
	uint64_t playerID;
};
static void (*packetCons)(void* self);
static void (*sendPacket)(void* self, void* packet);
static uint64_t* (*entityGetID)(void* self);
static void* playerActionPacketPtr = nullptr;
static bool remoteExtinguish = false;
static void (*origRemoveBlock)(void*, int, int, int);
static void hookRemoveBlock(void* tileSource, int x, int y, int z) {
#if defined(__i386__)
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x3A0443) {
#else
	if ((uintptr_t)__builtin_return_address(0) - handle->base == 0x2D7625) {
#endif
		if (!remoteExtinguish) {
			Level* level = *(Level**)((char*)tileSource + 0xC);
			PlayerActionPacket packet;
			packetCons((void*)&packet);
			packet.vtable = playerActionPacketPtr;
			packet.x = x;
			packet.y = y + 1;
			packet.z = z;
			packet.action = 8;
			Entity* localPlayer = getLocalPlayer(level);
			packet.playerID = *entityGetID(localPlayer);
		#if defined(__i386__)
			void* packetSender = *(void**)((char*)localPlayer->minecraft + 224);
		#else
			void* packetSender = *(void**)((char*)localPlayer->minecraft + 228);
		#endif
			sendPacket(packetSender, &packet);
		}
	}
	origRemoveBlock(tileSource, x, y, z);
}

static void (*extinguishFire)(void* level, void* tileSource, int x, int y, int z, char face);
static void handleExtinguishPacket(void* self, void* guid, PlayerActionPacket* packet) {
	if (packet->action == 8) {
		Entity* player = getPlayerByGuid(self, guid);
		if (player) {
			remoteExtinguish = true;
			extinguishFire(player->level, player->tileSource, packet->x, packet->y, packet->z, 0);
			remoteExtinguish = false;
		}
	}
}

static void (*origServerPlayerActionPacket)(void*, void*, PlayerActionPacket*);
static void hookServerPlayerActionPacket(void* self, void* guid, PlayerActionPacket* packet) {
	handleExtinguishPacket(self, guid, packet);
	origServerPlayerActionPacket(self, guid, packet);
}
static void hookClientPlayerActionPacket(void* self, void* guid, PlayerActionPacket* packet) {
	handleExtinguishPacket(self, guid, packet);
}

static Vec3 redstoneCoords;
static void (*origRedstoneOreParticle)(void*, void*, int, int, int);
static void hookRedstoneOreParticle(void* self, void* tileSource, int x, int y, int z) {
	redstoneCoords.a = x;
	redstoneCoords.b = y;
	redstoneCoords.c = z;
	origRedstoneOreParticle(self, tileSource, x, y, z);
}

static int furnaceData;
static int (*tileGetData)(void* tileSource, int x, int y, int z);
static void (*origFurnaceAnim)(void*, void*, int, int, int, Random*);
static void hookFurnaceAnim(void* self, void* tileSource, int x, int y, int z, Random* rand) {
	furnaceData = tileGetData(tileSource, x, y, z);
	origFurnaceAnim(self, tileSource, x, y, z, rand);
}

static bool isAdjustedCoordinate(float plus, float absolute) {
	return fabsf(plus - (absolute - 0.0625f)) < 0.001f || fabsf(plus - (absolute + 1.0625f)) < 0.001f;
}
static bool (*origAddParticle)(Level*, char, Vec3*, Vec3*, int);
static bool hookAddParticle(Level* self, char type, Vec3* pos, Vec3* vel, int var) {
	uintptr_t caller = (uintptr_t)__builtin_return_address(0) - handle->base;
	if (type == 8) {
		if (!isAdjustedCoordinate(pos->a, redstoneCoords.a)) pos->a += redstoneCoords.a;
		if (!isAdjustedCoordinate(pos->b, redstoneCoords.b)) pos->b += redstoneCoords.b;
		if (!isAdjustedCoordinate(pos->c, redstoneCoords.c)) pos->c += redstoneCoords.c;
#if defined(__i386__)
	} else if (caller == 0x2E5988 || caller == 0x2E59C0) {
#else
	} else if (caller == 0x260356 || caller == 0x26036C) {
#endif
		if (furnaceData == 3) pos->c += 0.52f;
		else if (furnaceData == 4) pos->a -= 0.52f;
	} else if (type == 2) var = 1;
	return origAddParticle(self, type, pos, vel, var);
}

static void (*glParam)(GLenum, GLenum, GLint);
static void (*origGLImg)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
static void hookGLImg(GLenum t, GLint lvl, GLint ifmt, GLsizei w, GLsizei h, GLint b, GLenum fmt, GLenum type, const void* px) {
	origGLImg(t, lvl, ifmt, w, h, b, fmt, type, px);
	if (t == GL_TEXTURE_2D && lvl == 0 && ((w & (w - 1)) || (h & (h - 1)))) {
		glParam(t, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glParam(t, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glParam(t, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glParam(t, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}
}

static int (*origSetTimePacket)(void*, void*);
static int hookSetTimePacket(void* self, void* stream) {
	if (levelPtr->stopTime >= 0) *(int*)((char*)self + 0x10) = levelPtr->stopTime;
	return origSetTimePacket(self, stream);
}

static int (*origMobRender)(void*, Entity*, Vec3*, float, float);
static int hookMobRender(void* self, Entity* ent, Vec3* a, float b, float partial) {
	if (!ent->riding) return origMobRender(self, ent, a, b, partial);

	float saved = ent->rotationInVehicle, savedPrev = ent->rotationInVehiclePrev;
	float diff = fmodf(saved - savedPrev, 360.0f);
	if (diff >= 180.0f) diff -= 360.0f;
	else if (diff < -180.0f) diff += 360.0f;
	ent->rotationInVehicle = ent->rotationInVehiclePrev = savedPrev + diff * partial;

	int res = origMobRender(self, ent, a, b, partial);
	ent->rotationInVehicle = saved;
	ent->rotationInVehiclePrev = savedPrev;
	return res;
}

static int mod_version = 3;
static void setup(const char* path) {
	const char* configs[] = {"gravel_paths", "no_skinpacks", "disabled_gplay", "cant_shovelpaths", "faster_boats", "zombies_nofleshdrop",
		"inedible_flesh", "rawchicken_nohunger", "no_babysquids", "no_ande_dior_gran", "no_ande_dior_gran_recipes", "entity_lighting_fix",
		"furnace_descs", "more_smeltable_ores", "save_all_chunks", "no_babyzombies", "wide_cyrillic", "removed_splashes", "flat_villages",
		"flat_survival", "lava_flame_decrease", "unrestrained_creative", "creative_no_start_items", "gamemodechange_savetimeinv", "slime_loot",
		"version_change"
	};
	int configs_size = sizeof(configs) / sizeof(configs[0]);
	int ini_version = ini_getl("", "version", 0, path);
	FILE* f = fopen(path, "r");
	if (f) {
		fclose(f);
		for (int i = 0; i < configs_size; i++) config[configs[i]] = ini_getl("", configs[i], 1, path);
		char server_name_c[256];
		ini_gets("", "server_name", "", server_name_c, 256, path);
		server_name = server_name_c;
		port = ini_getl("", "port", 19132, path);
		maxplayers = ini_getl("", "maxplayers", 5, path);
		if (ini_version != mod_version) {
			ini_version = -1;
			std::remove(path);
		}
	}
	if (ini_version != mod_version) {
		ini_putl("", "version", mod_version, path);
		for (int i = 0; i < configs_size; i++) {
			if (ini_version == -1) ini_putl("", configs[i], config[configs[i]], path);
			else {
				config[configs[i]] = true;
				ini_putl("", configs[i], 1, path);
			}
		}
		ini_puts("", "server_name", server_name.c_str(), path);
		ini_putl("", "port", port, path);
		ini_putl("", "maxplayers", maxplayers, path);
	}

	squidPtr = (void*)((uintptr_t)dlsym(handle, "_ZTV5Squid") + 8);
	minecartPtr = (void*)((uintptr_t)dlsym(handle, "_ZTV16MinecartRideable") + 8);
	boatPtr = (void*)((uintptr_t)dlsym(handle, "_ZTV4Boat") + 8);
	serverPlayerPtr = (void*)((uintptr_t)dlsym(handle, "_ZTV12ServerPlayer") + 8);
	fishingHookPtr = (void*)((uintptr_t)dlsym(handle, "_ZTV11FishingHook") + 8);
	villagerPtr = (void*)((uintptr_t)dlsym(handle, "_ZTV8Villager") + 8);
	postProcessingManager = (void*)((uintptr_t)dlsym(handle, "_ZN21PostprocessingManager8instanceE"));
	creativeItems = (std::vector<ItemInstance>*)((uintptr_t)dlsym(handle, "_ZN23CreativeInventoryScreen5itemsE"));
	directionFacing = (char*)((uintptr_t)dlsym(handle, "_ZN9Direction16DIRECTION_FACINGE"));
	directionOpposite = (int*)((uintptr_t)dlsym(handle, "_ZN9Direction18DIRECTION_OPPOSITEE"));
#if defined(__i386__)
	playerActionPacketPtr = (void*)((handle->base + 0x5F4F28) | THUMB_BIT);
#else
	playerActionPacketPtr = (void*)((handle->base + 0x3EE9C0) | THUMB_BIT);
#endif

	getCurLanguage = (std::string*(*)())(dlsym(handle, "_ZN4I18n18getCurrentLanguageEv"));
	getItemInstanceId = (int(*)(ItemInstance*))(dlsym(handle, "_ZNK12ItemInstance5getIdEv"));
	ItemInstanceCons = (void(*)(void*, int, int, int))(dlsym(handle, "_ZN12ItemInstanceC1Eiii"));
	addFurnaceRecipe = (void(*)(void*, int, ItemInstance*))(dlsym(handle, "_ZN14FurnaceRecipes16addFurnaceRecipeEiRK12ItemInstance"));
	updatePlayerSource = (void(*)(void*, float*, float))(dlsym(handle, "_ZN17PlayerChunkSource8centerAtERK4Vec3f"));
	getPlayerByGuid = (Entity*(*)(void*, void*))(dlsym(handle, "_ZN20ServerNetworkHandler9getPlayerERKN6RakNet10RakNetGUIDE"));
	redistributePacket = (void(*)(void*, void*, void*))(dlsym(handle, "_ZN20ServerNetworkHandler18redistributePacketEP6PacketRKN6RakNet10RakNetGUIDE"));
	getLocalPlayer = (Entity*(*)(void*))(dlsym(handle, "_ZN5Level14getLocalPlayerEv"));
	getFisher = (Entity*(*)(Entity*))(dlsym(handle, "_ZN11FishingHook8getOwnerEv"));
	releaseLocked = (void(*)(void*, void*))(dlsym(handle, "_ZN21PostprocessingManager8_releaseERK8ChunkPos"));
	getChunk = (void*(*)(void*, ChunkPos*))(dlsym(handle, "_ZN15ChunkViewSource16getExistingChunkERK8ChunkPos"));
	tileSourceCons = (void(*)(void*, void*, void*, bool, bool))(dlsym(handle, "_ZN10TileSourceC1ER5LevelR11ChunkSourcebb"));
	tileSourceDestr = (void(*)(void*))(dlsym(handle, "_ZN10TileSourceD1Ev"));
	getSeed = (int(*)(void*))(dlsym(handle, "_ZN5Level7getSeedEv"));
	villageCons = (void(*)(void*))(dlsym(handle, "_ZN14VillageFeatureC1Ev"));
#if defined(__i386__)
	villageDestr = (void(*)(void*))((handle->base + 0x319100) | THUMB_BIT);
	genRand32 = (int(*)(void*))((handle->base + 0x1675C0) | THUMB_BIT);
#else
	villageDestr = (void(*)(void*))((handle->base + 0x1A6850) | THUMB_BIT);
	genRand32 = (int(*)(void*))((handle->base + 0x173130) | THUMB_BIT);
#endif
	biomeSourceCons = (void(*)(void*, int, int))(dlsym(handle, "_ZN11BiomeSourceC1Ej13GeneratorType"));
	largeFeatureApply = (int(*)(void*, void*, void*, void*, Random*))(dlsym(handle, "_ZN12LargeFeature5applyEP11ChunkSourceR10LevelChunkP11BiomeSourceR6Random"));
	invLinkItem = (void(*)(void*, int, int))(dlsym(handle, "_ZN16FillingContainer8linkSlotEii"));
	getItemInstanceMax = (int(*)(ItemInstance*))(dlsym(handle, "_ZNK12ItemInstance15getMaxStackSizeEv"));
	getContainerItem = (ItemInstance*(*)(void*, int))(dlsym(handle, "_ZNK16FillingContainer7getItemEi"));
	getSlimeSize = (int(*)(void*))(dlsym(handle, "_ZNK5Slime12getSlimeSizeEv"));
	isEmptyTile = (bool(*)(void*, int, int, int))(dlsym(handle, "_ZN10TileSource11isEmptyTileEiii"));
#if defined(__i386__)
	tryLock = (ChunkPos(*)(void*, void*))(dlsym(handle, "_ZN21PostprocessingManager7tryLockERK8ChunkPos"));
	getTile = (Tile(*)(void*, int, int, int))(dlsym(handle, "_ZN10TileSource7getTileEiii"));
	glParam = (void(*)(GLenum, GLenum, GLint))(*(void**)(handle->base + 0x652C28));
#else
	tryLock = (void(*)(void*, void*, void*))(dlsym(handle, "_ZN21PostprocessingManager7tryLockERK8ChunkPos"));
	getTile = (void(*)(void*, void*, int, int, int))(dlsym(handle, "_ZN10TileSource7getTileEiii"));
	glParam = (void(*)(GLenum, GLenum, GLint))(*(void**)(handle->base + 0x44AC3C));
#endif
	isEntityChunkLoaded = (bool(*)(void*, TilePos*, TilePos*))(dlsym(handle, "_ZN10TileSource11hasChunksAtERK7TilePosS2_"));
	entitySetPos = (void(*)(Entity*, void*))(dlsym(handle, "_ZN6Entity6setPosERK4Vec3"));
	getPlayerByID = (Entity*(*)(void*, uint64_t, bool))(dlsym(handle, "_ZN16MultiPlayerLevel9getEntityE14EntityUniqueIDb"));
	getProfession = (int(*)(Entity*))(dlsym(handle, "_ZN8Villager13getProfessionEv"));
	setProfession = (void(*)(Entity*, int))(dlsym(handle, "_ZN8Villager13setProfessionEi"));
	broadcastEntityEvent = (void(*)(Level*, Entity*, char))(dlsym(handle, "_ZN5Level20broadcastEntityEventEP6Entityc"));
	packetCons = (void(*)(void*))(dlsym(handle, "_ZN6PacketC2Ev"));
	entityGetID = (uint64_t*(*)(void*))(dlsym(handle, "_ZNK6Entity11getUniqueIDEv"));
	sendPacket = (void(*)(void*, void*))(dlsym(handle, "_ZN18RakNetPacketSender4sendERK6Packet"));
	extinguishFire = (void(*)(void*, void*, int, int, int, char))(dlsym(handle, "_ZN5Level14extinguishFireER10TileSourceiiia"));
	tileGetData = (int(*)(void*, int, int, int))(dlsym(handle, "_ZN10TileSource7getDataEiii"));

	if (config["gravel_paths"] || config["flat_villages"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN12VillagePiece10biomeBlockE8FullTile") | THUMB_BIT),
				(void*)hookVillageBiomeBlock, (void**)&origVillageBiomeBlock);

	if (config["no_skinpacks"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN14SkinRepositoryC1ER9GameStoreR8TexturesRKSs") | THUMB_BIT),
		(void*)hookSkinRepo, (void**)&origSkinRepo);

	if (config["cant_shovelpaths"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN10ShovelItem5useOnEP12ItemInstanceP6Playeriiiafff") | THUMB_BIT),
				(void*)hookShovelUseOn, (void**)&origShovelUseOn);

	if (config["faster_boats"]) {
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN4Boat12_paddleForceE4Side") | THUMB_BIT),
					(void*)hookPaddleForce, (void**)&origPaddleForce);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN4Boat14_addPaddleTimeE4Sidef") | THUMB_BIT),
					(void*)hookAddPaddleTime, (void**)&origAddPaddleTime);
	}

	if (config["zombies_nofleshdrop"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN6Zombie12getDeathLootEv") | THUMB_BIT),
				(void*)hookZombieDrop, (void**)&origZombieDrop);

	if (config["inedible_flesh"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN8FoodItem3useER12ItemInstanceR6Player") | THUMB_BIT),
				(void*)hookUseFood, (void**)&origUseFood);

	if (config["rawchicken_nohunger"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN8FoodItem12setEatEffectEiiif") | THUMB_BIT),
				(void*)hookSetFoodEffect, (void**)&origSetFoodEffect);

	if (config["no_babysquids"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN9AgableMob6setAgeEi") | THUMB_BIT),
				(void*)hookSetAge, (void**)&origSetAge);

	if (config["no_ande_dior_gran"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN14BiomeDecorator17decorateDepthSpanEP10TileSourceR6RandomRK7TilePosiRSt10unique_ptrI7FeatureSt14default_deleteIS8_EEii") | THUMB_BIT),
				(void*)hookBiomeDec, (void**)&origBiomeDec);

	if (config["no_ande_dior_gran_recipes"]) {
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN7Recipes15addShapedRecipeERK12ItemInstanceRKSsS4_RKSt6vectorINS_4TypeESaIS6_EE") | THUMB_BIT),
					(void*)hookAddShapedRecipe, (void**)&origAddShapedRecipe);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN7Recipes15addShapedRecipeERK12ItemInstanceRKSsRKSt6vectorINS_4TypeESaIS6_EE") | THUMB_BIT),
					(void*)hookAddShapedRecipe2, (void**)&origAddShapedRecipe2);
	}

	if (config["entity_lighting_fix"]) {
	#if defined(__i386__)
		uint16_t patch = 0x04EB;
		mprotectPatch(0x1E1329, &patch, 2, true);
	#else
		uint16_t patch = 0xE002;
		mprotectPatch(0x1BCB84, &patch, 2, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZNK6Player16fixSpawnPositionER7TilePosSt6vectorIP10TileSourceSaIS4_EE") | THUMB_BIT),
				(void*)hookFixSpawnPos, (void**)&origFixSpawnPos);

	if (config["furnace_descs"]) {
		InitDescriptions();
	#if defined(__i386__)
		str_convert = (void(*)(void*, std::string*))(0x4C5460 + handle->base);
	#else
		str_convert = (void(*)(void*, std::string*))(0x37E699 + handle->base);
	#endif
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN13FurnaceScreen12updateResultEPK12ItemInstance") | THUMB_BIT),
					(void*)hookUpdateResult, (void**)&origUpdateResult);
	}

	if (config["more_smeltable_ores"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN14FurnaceRecipesC2Ev") | THUMB_BIT),
				(void*)hookFurnaceCons, (void**)&origFurnaceCons);

	{ // mushislands_fix
	#if defined(__i386__)
		uint16_t patch = 0x8E0F;
		mprotectPatch(0x188915, &patch, 2, true);
	#else
		uint16_t patch = 0xDD72;
		mprotectPatch(0x1869FE, &patch, 2, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN5Level16_createGeneratorE13GeneratorType") | THUMB_BIT),
				(void*)hookCreateGenerator, (void**)&origCreateGenerator);
	if (config["save_all_chunks"]) {
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZNK10LevelChunk16needsTerrainSaveEi") | THUMB_BIT),
					(void*)hookTerrainSave, (void**)&origTerrainSave);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN10LevelChunk8setSavedEv") | THUMB_BIT),
					(void*)hookChunkSetSaved, (void**)&origChunkSetSaved);
	}

	if (config["no_babyzombies"]) {
	#if defined(__i386__)
		uint16_t patch = 0x9090;
		mprotectPatch(0x3A2B5E, &patch, 2, false);
	#else
		float patch = 0.0f;
		mprotectPatch(0x2D94D0, &patch, 4, false);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN7BedTile3useEP6Playeriii") | THUMB_BIT),
				(void*)hookBedUse, (void**)&origBedUse); // bedkick_fix

	{ // minecart and boat fixes
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN6Player9tickWorldERK4Tick") | THUMB_BIT),
					(void*)hookTickWorld, (void**)&origTickWorld);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN6Entity4tickER10TileSource") | THUMB_BIT),
					(void*)hookEntityTick, (void**)&origEntityTick);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN20ServerNetworkHandler6handleERKN6RakNet10RakNetGUIDEP16MovePlayerPacket") | THUMB_BIT),
					(void*)hookServerPlayerMoveHandler, (void**)&origServerPlayerMoveHandler);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN20MovementInterpolator4tickER6Entity") | THUMB_BIT),
					(void*)hookInterpolatorTick, (void**)&origInterpolatorTick);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN26LegacyClientNetworkHandler6handleERKN6RakNet10RakNetGUIDEP16MovePlayerPacket") | THUMB_BIT),
					  (void*)hookClientHandlePlayerMove, (void**)&origClientHandlePlayerMove);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN6Entity11startRidingERS_") | THUMB_BIT),
					  (void*)hookStartRiding, (void**)&origStartRiding);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11MobRenderer6renderER6EntityRK4Vec3ff") | THUMB_BIT),
				  (void*)hookMobRender, (void**)&origMobRender); // headstutter_fix
	#if defined(__i386__)
		uint16_t patch = 0x0FEB;
		mprotectPatch(0x3B7A6F, &patch, 2, true);
	#else
		uint16_t patch = 0x2300;
		mprotectPatch(0x2E520C, &patch, 2, true);
	#endif
	}

	{ // flyanimation_fix
	#if defined(__i386__)
		uint64_t patch = 0x9090909090909090;
		mprotectPatch(0x36E209, &patch, 8, true);
	#else
		uint32_t patch = 0xBF00BF00;
		mprotectPatch(0x2BB05E, &patch, 4, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11Tessellator8vertexUVEfffff") | THUMB_BIT),
				(void*)hookAppendGlyph, (void**)&origAppendGlyph);
	if (config["wide_cyrillic"]) {
	#if defined(__i386__)
		wideCharVec = (std::vector<int32_t>*)(handle->base + 0x112D460);
		unsigned char patch[] = {0x89, 0xC2, 0x31, 0xF6, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
		mprotectPatch(0x18C8A8, patch, 16, true);
	#else
		wideCharVec = (std::vector<int32_t>*)(handle->base + 0xF22F80);
		uint32_t patch = 0x0A00F240;
		mprotectPatch(0x192878, &patch, 4, true);
	#endif
		for (int i = 0x0400; i <= 0x04FF; i++) wideCharVec->push_back(i);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN4Font10_buildCharERSt6vectorINS_9GlyphQuadESaIS1_EEiRK5Colorbffb") | THUMB_BIT),
					(void*)hookBuildChar, (void**)&origBuildChar);
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZNK4Font12getCharWidthEib") | THUMB_BIT),
					(void*)hookGetCharWidth, (void**)&origGetCharWidth);
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZNK6Entity18getPosExtrapolatedEf") | THUMB_BIT),
				(void*)hookGetFisherPosExtrapolated, (void**)&origGetFisherPosExtrapolated); // fishing_mp_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN17SynchedEntityData12assignValuesEPSt6vectorISt10unique_ptrI8DataItemSt14default_deleteIS2_EESaIS5_EEP6Entity") | THUMB_BIT),
				  (void*)hookEntityAssignData, (void**)&origEntityAssignData); // villager_prof_mp_fix, fishing_mp_fix

	if (config["removed_splashes"]) {
	#if defined(__i386__)
		uintptr_t addr = 0x651400;
	#else
		uintptr_t addr = 0x4493D8;
	#endif
		const char** old_splashes = *(const char***)(addr + handle->base);
		for (int i = 0; i < 313; i++) splashes[i] = old_splashes[i];
		for (int i = 0; i < 10; i++) splashes[313 + i] = new_splashes[i];
		splashes[60] = new_splashes[10];
		splashes[143] = new_splashes[11];
		splashes[211] = new_splashes[12];
		const char** ptr = splashes;
		mprotectPatch(addr, &ptr, 4, false);
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN14ProgressScreen18getProgressMessageEv") | THUMB_BIT),
					(void*)hookProgressMessage, (void**)&origProgressMessage); // progressmsg_lang_fix

	if (config["flat_villages"]) {
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN15FlatLevelSource9loadChunkER10LevelChunk") | THUMB_BIT),
					(void*)hookFlatLoadChunk, (void**)&origFlatLoadChunk);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN12VillagePiece22getAverageGroundHeightEP10TileSourceRK11BoundingBox") | THUMB_BIT),
					(void*)hookGetVillageHeight, (void**)&origGetVillageHeight);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11BiomeSource12containsOnlyEiiiRKSt6vectorIiSaIiEE") | THUMB_BIT),
					(void*)hookVillageBiomeAllowed, (void**)&origVillageBiomeAllowed);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN15FlatLevelSource11postProcessER15ChunkViewSource") | THUMB_BIT),
					  (void*)hookFlatPostProcess, nullptr);
	#if defined(__i386__)
		uint8_t patch[] = { 0xC6, 0x44, 0x24, 0x08, 0x02 };
		mprotectPatch(0x16BC7C, &patch, 5, true);
	#else
		uint16_t patch = 0x2202;
		mprotectPatch(0x172D80, &patch, 2, true);
	#endif
	}

	{ // villagers_spawn_fix, flat_villages
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN16StructureFeature11postProcessEP10TileSourceR6Randomii") | THUMB_BIT),
					(void*)hookStructurePostProcess, (void**)&origStructurePostProcess);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN16StructureFeature17postProcessMobsAtEP10TileSourceiiR6Random") | THUMB_BIT),
					(void*)hookStructurePostProcessMobs, (void**)&origStructurePostProcessMobs);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN3Mob12checkDespawnEPS_") | THUMB_BIT),
					(void*)hookMobCheckDespawn, (void**)&origMobCheckDespawn);
	}

	{ // srvlist_freeze_fix
	#if defined(__i386__)
		uint64_t patch = 0x00909090909090;
		mprotectPatch(0x400100, &patch, 6, true);
	#else
		uint16_t patch = 0xBF00;
		mprotectPatch(0x315D78, &patch, 2, true);
	#endif
	}

	if (config["flat_survival"]) {
	#if defined(__i386__)
		uint32_t patch = 0x0090C031;
		mprotectPatch(0x3684E8, &patch, 3, true);
		uint16_t patch2 = 0x9090;
		mprotectPatch(0x3658A1, &patch2, 2, true);
	#else
		uint32_t patch = 0xBF002700;
		mprotectPatch(0x2B7A9E, &patch, 4, true);
		uint16_t patch2 = 0xBF00;
		mprotectPatch(0x2B60F2, &patch2, 2, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN14ParticleEngine8instanceE12ParticleTypeRK4Vec3S3_i") | THUMB_BIT),
					(void*)hookParticleInstance, (void**)&origParticleInstance); // food_particles_fix

	if (config["lava_flame_decrease"]) {
	#if defined(__i386__)
		uint8_t patch1[] = {0xBF, 0xAB, 0xAA, 0xAA, 0xAA};
		mprotectPatch(0x397683, patch1, sizeof(patch1), true);

		uint8_t patch2[] = {0xC1, 0xEA, 0x01, 0x8D, 0x04, 0x52};
		mprotectPatch(0x397694, patch2, sizeof(patch2), true);

		uint8_t patch3[] = {0x83, 0xE8, 0x01};
		mprotectPatch(0x3976A1, patch3, sizeof(patch3), true);

		uint8_t patch4[] = {0xC1, 0xEA, 0x01, 0x8D, 0x04, 0x52};
		mprotectPatch(0x3976B8, patch4, sizeof(patch4), true);

		uint8_t patch5[] = {0x83, 0xE8, 0x01};
		mprotectPatch(0x3976C8, patch5, sizeof(patch5), true);

		uint8_t patch6[] = {0xC1, 0xEA, 0x01};
		mprotectPatch(0x3976E1, patch6, sizeof(patch6), true);

		uint8_t patch7[] = {0x8D, 0x04, 0x52};
		mprotectPatch(0x3976E4, patch7, sizeof(patch7), true);

		uint8_t patch8[] = {0x83, 0xEF, 0x01};
		mprotectPatch(0x3976EE, patch8, sizeof(patch8), true);
	#else
		uint64_t patch = 0x27AAF6CA27ABF64A;
		mprotectPatch(0x2D20CA, &patch, 8, true);

		uint64_t patch2 = 0x000242EB020852;
		mprotectPatch(0x2D20F8, &patch2, 6, true);

		uint32_t patch3 = 0x0901F1A9;
		mprotectPatch(0x2D210E, &patch3, 4, true);

		uint64_t patch4 = 0x0343EB030353EA4F;
		mprotectPatch(0x2D211C, &patch4, 8, true);

		uint32_t patch5 = 0x0801F1A8;
		mprotectPatch(0x2D212A, &patch5, 4, true);

		uint16_t patch6 = 0x0876;
		mprotectPatch(0x2D2216, &patch6, 2, true);

		uint32_t patch7 = 0x0646EB06;
		mprotectPatch(0x2D2218, &patch7, 4, true);

		uint16_t patch8 = 0x3F01;
		mprotectPatch(0x2D2220, &patch8, 2, true);
	#endif
	}

	if (config["unrestrained_creative"]) {
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN16FillingContainer13linkEmptySlotEi") | THUMB_BIT),
					(void*)hookLinkEmptySlot, (void**)&origLinkEmptySlot);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN16FillingContainer7setItemEiP12ItemInstance") | THUMB_BIT),
					(void*)hookSlotSetItem, (void**)&origSlotSetItem);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN23CreativeInventoryScreen21populateFilteredItemsEv") | THUMB_BIT),
					(void*)hookAddCreativeItems, (void**)&origAddCreativeItems);

		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN23SurvivalInventoryScreen23addItemForInventoryPaneERi") | THUMB_BIT),
					(void*)hookSurvivalInvSelect, (void**)&origSurvivalInvSelect);

	#if defined(__i386__)
		uint16_t patch = 0x9090;
		mprotectPatch(0x401FE3, &patch, 2, true); // opening chests 1

		uint16_t patch2 = 0x9090;
		mprotectPatch(0x291B6D, &patch2, 2, true); // opening chests 2

		uint64_t patch3 = 0x90000002EDE900B0;
		mprotectPatch(0x2C4764, &patch3, 8, true); // slot counts in containers

		uint16_t patch4 = 0x9090;
		mprotectPatch(0x2D9DDA, &patch4, 2, true); // receiving items 1

		uint16_t patch5 = 0x9090;
		mprotectPatch(0x195181, &patch5, 2, true); // receiving items 2

		uint64_t patch6 = 0xFFFFFFFFB8;
		mprotectPatch(0x32D625, &patch6, 5, true); // no slot swapping

		uint16_t patch7 = 0x9090;
		mprotectPatch(0x26F02B, &patch7, 2, true); // dropping items

		uint16_t patch8 = 0x9090;
		mprotectPatch(0x291B0D, &patch2, 2, true); // opening furnaces

		uint64_t patch9 = 0x909090909090;
		mprotectPatch(0x193E76, &patch9, 6, true); // transfering items to furnaces

		uint16_t patch10 = 0x9090;
		mprotectPatch(0x291A2D, &patch10, 2, true); // opening crafting tables

		uint16_t patch11 = 0x9090;
		mprotectPatch(0x291AAD, &patch11, 2, true); // opening stonecutters

		uint16_t patch12 = 0x0EEB;
		mprotectPatch(0x19FEE0, &patch12, 2, true); // using nether reactors

		uint32_t patch13 = 0x400045C6;
		mprotectPatch(0x2C9048, &patch13, 4, true); // default items count increase from 5 to 64

		uint64_t patch14 = 0x909090909090;
		mprotectPatch(0x2AFCA3, &patch14, 6, true); // don't set the client's selected slot amount to 200
	#else
		uint16_t patch = 0xBF00;
		mprotectPatch(0x31756A, &patch, 2, true); // opening chests 1

		uint16_t patch2 = 0xE000;
		mprotectPatch(0x22A8A6, &patch2, 2, true); // opening chests 2

		uint32_t patch3 = 0x42802600;
		mprotectPatch(0x24ADB4, &patch3, 4, true); // slot counts in containers

		uint16_t patch4 = 0xBF00;
		mprotectPatch(0x25936E, &patch4, 2, true); // receiving items 1

		uint16_t patch5 = 0xBF00;
		mprotectPatch(0x18CF06, &patch5, 2, true); // receiving items 2

		uint32_t patch6 = 0x30FFF04F;
		mprotectPatch(0x28DE1A, &patch6, 4, true); // no slot swapping

		uint16_t patch7 = 0xBF00;
		mprotectPatch(0x21257A, &patch7, 2, true); // dropping items

		uint16_t patch8 = 0xE000;
		mprotectPatch(0x22A876, &patch2, 2, true); // opening furnaces

		uint16_t patch9 = 0xBF00;
		mprotectPatch(0x18C408, &patch9, 2, true); // transfering items to furnaces

		uint16_t patch10 = 0xBF00;
		mprotectPatch(0x22A7F0, &patch10, 2, true); // opening crafting tables

		uint16_t patch11 = 0xE000;
		mprotectPatch(0x22A848, &patch11, 2, true); // opening stonecutters

		uint32_t patch12 = 0x2000BF00;
		mprotectPatch(0x18979A, &patch12, 4, true); // using nether reactors

		uint16_t patch13 = 0x2740;
		mprotectPatch(0x24ED60, &patch13, 2, true); // default items count increase from 5 to 64

		uint16_t patch14 = 0xBF00;
		mprotectPatch(0x23C30A, &patch14, 2, true); // don't set the client's selected slot amount to 200
	#endif
	}

	if (config["unrestrained_creative"] || config["creative_no_start_items"]) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN9Inventory12setupDefaultEv") | THUMB_BIT),
				(void*)hookInvSetup, (void**)&origInvSetup);

	if (config["gamemodechange_savetimeinv"]) {
		ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN9LevelDataC1EOS_") | THUMB_BIT),
					  (void*)hookMoveLevelData, (void**)&origMoveLevelData); // don't reset time
	#if defined(__i386__)
		uint8_t patch[] = {0xE9, 0xCA, 0xFD, 0xFF, 0xFF, 0x90};
		mprotectPatch(0x367E79, &patch, 6, true); // don't reset inventory
	#else
		uint16_t patch = 0xBF00;
		mprotectPatch(0x2B75DE, &patch, 2, true); // don't reset inventory
	#endif
	}

	if (config["slime_loot"]) {
		void* fun = (void*)hookSlimeDropLoot;
	#if defined(__i386__)
		mprotectPatch(0x5FE5F0, &fun, 4, true);
	#else
		mprotectPatch(0x3F7968, &fun, 4, true);
	#endif
	}

	if (config["version_change"]) {
	#if defined(__i386__)
		uint16_t patch = 0x0002;
		mprotectPatch(0x3D2335, &patch, 2, true);
	#else
		uint16_t patch = 0x2102;
		mprotectPatch(0x2F154A, &patch, 2, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN14WoolCarpetTile10canSurviveEP10TileSourceiii") | THUMB_BIT),
				(void*)hookCarpetCanSurvive, (void**)&origCarpetCanSurvive); // carpet_dupe_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN20MovementInterpolator6lerpToERK4Vec3RK4Vec2i") | THUMB_BIT),
				(void*)hookInterpolatorLerpTo, (void**)&origInterpolatorLerpTo); // invis_entities_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN12VillagePiece10placeBlockEP10TileSource8FullTileiiiRK11BoundingBox") | THUMB_BIT),
				  (void*)hookVillagePlaceBlock, (void**)&origVillagePlaceBlock); // village_furnace_fix

	{ // lang_scroll_fix
	#if defined(__i386__)
		uint64_t patch = 0x9090909090;
		mprotectPatch(0x207400, &patch, 5, true);
	#else
		uint32_t patch = 0xBF00BF00;
		mprotectPatch(0x1D20E8, &patch, 4, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN14PlayerRenderer10renderHandER6Playerf") | THUMB_BIT),
				  (void*)hookRenderHand, (void**)&origRenderHand); // riding_hand_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN3Mob4hurtER18EntityDamageSourcei") | THUMB_BIT),
				(void*)hookMobHurt, (void**)&origMobHurt); // riding_walk_anim_fix

	if (maxplayers != 5 || port != 19132) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN9Minecraft15hostMultiplayerEii") | THUMB_BIT),
				(void*)hookHostMultiplayer, (void**)&origHostMultiplayer);

	if (server_name.size()) ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN20ServerNetworkHandler24allowIncomingConnectionsESs") | THUMB_BIT),
				  (void*)hookServerStart, (void**)&origServerStart);

	
	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN6Entity10stopRidingEb") | THUMB_BIT),
				  (void*)hookStopRide, (void**)&origStopRide); // remoteplayerkick_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN6Entity15checkFallDamageEfb") | THUMB_BIT),
				  (void*)hookCheckDmg, (void**)&origCheckDmg); // remoteplayerfall_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN3Mob4healEi") | THUMB_BIT),
				  (void*)hookHealMob, (void**)&origHealMob); // remotepeacefulheal_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11LocalPlayer6hurtToEi") | THUMB_BIT),
				  (void*)hookSetPlayerHealthMp, (void**)&origSetPlayerHealthMp); // remotehealindicator_fix

	{ // fishhookmob_mp_fix
	#if defined(__i386__)
		uint32_t patch = 0x9090C038;
		mprotectPatch(0x1E011B, &patch, 4, true);
	#else
		uint16_t patch = 0x2300;
		mprotectPatch(0x1BC238, &patch, 2, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11FishingHook5_initEv") | THUMB_BIT),
				  (void*)hookFishHookInit, (void**)&origFishHookInit); // hookednothingdmg_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11FishingHook8retrieveEv") | THUMB_BIT),
				  (void*)hookRetrieve, (void**)&origRetrieve); // fishhookdmg_mp_fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11FishingHook17handleEntityEventEc") | THUMB_BIT),
				  (void*)hookFishHookEvent, (void**)&origFishHookEvent); // fishnibble_client

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11FishingHook13_serverNibbleEv") | THUMB_BIT),
				  (void*)hookFishHookNibble, (void**)&origFishHookNibble); // fishnibble_server
	
	{ // remoteplayerhotbarrejoin_fix
	#if defined(__i386__)
		uint64_t patch = 0x00000028E9;
		mprotectPatch(0x2AFCA9, &patch, 5, true);
	#else
		uint16_t patch = 0xE00A;
		mprotectPatch(0x23C30C, &patch, 2, true);
	#endif
	}

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN26LegacyClientNetworkHandler6handleERKN6RakNet10RakNetGUIDEP17UpdateBlockPacket") | THUMB_BIT),
				  (void*)hookClientUpdateBlockPacket, (void**)&origClientUpdateBlockPacket); // packet order fix

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN10TileSource10removeTileEiii") | THUMB_BIT),
				  (void*)hookRemoveBlock, (void**)&origRemoveBlock); // send fire extinguish packet

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN20ServerNetworkHandler6handleERKN6RakNet10RakNetGUIDEP18PlayerActionPacket") | THUMB_BIT),
				  (void*)hookServerPlayerActionPacket, (void**)&origServerPlayerActionPacket); // handle extinguish packet on server

	{ // handle extinguish packet on client
		void* fun = (void*)hookClientPlayerActionPacket;
	#if defined(__i386__)
		mprotectPatch(0x60384C, &fun, 4, true);
	#else
		mprotectPatch(0x3FE304, &fun, 4, true);
	#endif
	}

	#if defined(__i386__) // fix redstone ore particles
		ZzHookReplace((void*)((handle->base + 0x33BFE0) | THUMB_BIT),(void*)hookRedstoneOreParticle, (void**)&origRedstoneOreParticle);
	#else
		ZzHookReplace((void*)((handle->base + 0x2958E8) | THUMB_BIT),(void*)hookRedstoneOreParticle, (void**)&origRedstoneOreParticle);
	#endif

	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN11FurnaceTile11animateTickEP10TileSourceiiiP6Random") | THUMB_BIT),
				  (void*)hookFurnaceAnim, (void**)&origFurnaceAnim); // fix burning furnace particles
	
	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN5Level11addParticleE12ParticleTypeRK4Vec3S3_i") | THUMB_BIT),
				  (void*)hookAddParticle, (void**)&origAddParticle); // fix the particles above + bow max shot ones

	#if defined(__i386__) // alwaysday_mp_fix
		ZzHookReplace((void*)((handle->base + 0x1C0160) | THUMB_BIT),(void*)hookSetTimePacket, (void**)&origSetTimePacket);
	#else
		ZzHookReplace((void*)((handle->base + 0x1A8A24) | THUMB_BIT),(void*)hookSetTimePacket, (void**)&origSetTimePacket);
	#endif

	{ // opengles 2 black fishing bobber fix
	#if defined(__i386__)
		ZzHookReplace(*(void**)(handle->base + 0x652C18), (void*)hookGLImg, (void**)&origGLImg);
	#else
		ZzHookReplace(*(void**)(handle->base + 0x44AC2C), (void*)hookGLImg, (void**)&origGLImg);
	#endif
	}

	{ // telemetry disabled
	#if defined(__i386__)
		uint64_t patch = 0x9090909090;
		mprotectPatch(0x2750E1, &patch, 5, true);
	#else
		uint32_t patch = 0xBF00BF00;
		mprotectPatch(0x2133CA, &patch, 4, true);
	#endif
	}

	if (config["disabled_gplay"]) {
	#if defined(__i386__)
		uint32_t patch = 0x12EBFF31;
		mprotectPatch(0x2882A9, &patch, 4, true);
		uint64_t patch2 = 0x909090C031;
		mprotectPatch(0x2CB219, &patch2, 5, true);
		uint16_t patch3 = 0x37EB;
		mprotectPatch(0x2CE2F8, &patch3, 2, true);
		uint64_t patch4 = 0x9090909090;
		mprotectPatch(0x2750EF, &patch4, 5, true);
		uint16_t patch5 = 0x9090;
		mprotectPatch(0x2E12B9, &patch5, 2, true);
	#else
		uint64_t patch = 0xE00246832000;
		mprotectPatch(0x22514C, &patch, 6, true);
		uint32_t patch2 = 0xBF00BF00;
		mprotectPatch(0x24F99E, &patch2, 4, true);
		uint16_t patch3 = 0xE00D;
		mprotectPatch(0x251252, &patch3, 2, true);
		uint16_t patch4 = 0x4770;
		mprotectPatch(0x2133D6, &patch4, 2, true);
		uint16_t patch5 = 0xBF00;
		mprotectPatch(0x25D2BE, &patch5, 2, true);
	#endif
	}
}

static void (*origStart)(void*, void* engine);
static void hookStart(void* self, void* engine) {
	origStart(self, engine);
	char path[100];
	strcpy(path, *(const char**)((char*)self + 0x64));
	strcat(path, "/games/com.mojang/minecraftpe/better011.txt");
	setup(path);
}

#if defined(NINECRAFT)
static bool mouse_grabbed = false;
static bool ctrl_pressed = false;
static Entity** playerPtr = nullptr;

void ninecraft_mod_on_minecraft_grab_mouse(void* minecraft, int version_id) {
	mouse_grabbed = true;
}

void ninecraft_mod_on_minecraft_release_mouse(void* minecraft, int version_id) {
	mouse_grabbed = false;
}

void ninecraft_mod_on_key_pressed(int key) {
	if (key == 113) ctrl_pressed = true;
	if (mouse_grabbed && key == 45) { // q // code taken from ninecraft source
		Entity* player = *playerPtr;
		if (player && player->creative && config["unrestrained_creative"]) {
			void* item_instance = nullptr;
			item_instance = ((void*(*)(void*))dlsym(handle, "_ZNK9Inventory15getSelectedItemEv"))(player->inventory);
			if (!item_instance) return;
			bool is_empty = ((bool(*)(void*))dlsym(handle, "_ZNK12ItemInstance6isNullEv"))(item_instance);
			if (is_empty) return;

			void* item_instance_copy = ((void*(*)(void*, void*))dlsym(handle, "_ZN12ItemInstance5cloneEPKS_"))(item_instance, NULL);
			if (!ctrl_pressed) {
				*(int8_t*)item_instance_copy = 1;
				*(int8_t*)item_instance -= 1;
			}
			if (*(int8_t*)item_instance < 1 || ctrl_pressed) {
				auto slots_vec = (std::vector<void*>*)((char*)player->inventory + 16);
				for (int i = 0; i < slots_vec->size(); i++) {
					if (slots_vec->at(i) == item_instance) {
						((void(*)(void*, int))dlsym(handle, "_ZN16FillingContainer7releaseEi"))(player->inventory, i);
						((void(*)(void*, int))dlsym(handle, "_ZN16FillingContainer22compressLinkedSlotListEi"))(player->inventory, i);
						break;
					}
				}
			}
			((void(*)(void*, void*, bool))dlsym(handle, "_ZN11LocalPlayer4dropEPK12ItemInstanceb"))(player, item_instance_copy, false);
		}
	}
}

void ninecraft_mod_on_key_released(int key) {
	if (key == 113) ctrl_pressed = false;
}

void ninecraft_mod_on_minecraft_init(void* minecraft, int version_id) {
	if (version_id != 48) exit(0); // 0.11.1
#if defined(__i386__)
	playerPtr = (Entity**)((char*)minecraft + 0x148);
#else
	playerPtr = (Entity**)((char*)minecraft + 0x14C);
#endif
}

void ninecraft_mod_on_load(void* minecraft_handle, int version_id) {
	handle = (soinfo2*)minecraft_handle;
	setup("./storage/games/com.mojang/minecraftpe/better011.txt");
}

#else
JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void* reserved) {
	handle = (soinfo2*)dlopen("libminecraftpe.so", RTLD_LAZY);
	ZzHookReplace((void*)((uintptr_t)dlsym(handle, "_ZN19AppPlatform_android10initConstsEP6ENGINE") | THUMB_BIT),
				  (void*)hookStart, (void**)&origStart);
	const char* error = dlerror();
	if (error) __android_log_print(ANDROID_LOG_INFO, "Better 0.11", "dlerror: %s", error);
	return JNI_VERSION_1_2;
}
#endif