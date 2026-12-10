#ifndef STANDALONE_SERVER
#include "gui/screens/JavaChatActionsScreen.h"
#include "gui/screens/JavaConnectScreen.h"
#include "../network/java/JavaEntityAdapter.h"
#include "gui/screens/JavaInventoryScreen.h"
#include "../network/java/JavaGameMode.h"
#include "gui/screens/JavaDialogScreen.h"
#include "../network/java/JavaGameSession.h"
#include "../network/java/JavaLevel.h"
#include "../network/java/JavaLocalPlayer.h"
#include "../network/java/JavaHealth.h"
#include "../network/java/JavaPackFontRuntime.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/DisconnectionScreen.h"
#endif
#endif
#include "Minecraft.h"
#include "../world/level/portal/PortalForcer.h"
#include <set>
#ifndef STANDALONE_SERVER
#include "gui/screens/ChatScreen.h"
#endif
#include <cstdlib>
#include "client/player/input/IBuildInput.h"

#if defined(APPLE_DEMO_PROMOTION)
    #define NO_NETWORK
#endif

#if defined(RPI)
	#define CREATORMODE
#endif

#include "../network/RakNetInstance.h"
#include "../world/level/chunk/ChunkCollectionGate.h"
#include "../network/ClientSideNetworkHandler.h"
#include "../network/ServerSideNetworkHandler.h"
//#include "../network/Packet.h"
#include "../world/entity/player/Inventory.h"
#include "../world/level/chunk/ChunkCache.h"
#include "../world/level/GrassColor.h"
#include "../world/level/FoliageColor.h"
#include "../world/level/dimension/AmbientLight.h"
#include "../world/level/dimension/FireSpread.h"
#include "../world/level/tile/Tile.h"
#include "../world/level/storage/LevelStorageSource.h"
#include "../world/level/storage/LevelStorage.h"
#include "../world/level/storage/MemoryLevelStorage.h"
#include "../world/level/storage/LevelData.h"
#include "../world/level/LevelSettings.h"
#include "player/input/KeyboardInput.h"
#include "../platform/input/ControllerActionKeys.h"
#ifndef STANDALONE_SERVER
#include "player/input/touchscreen/TouchInputHolder.h"
#endif
#include "player/LocalPlayer.h"
#include "gamemode/CreativeMode.h"
#include "gamemode/SurvivalMode.h"
#include "player/LocalPlayer.h"
#ifndef STANDALONE_SERVER
#include "particle/ParticleEngine.h"
#include "particle/JavaGustParticle.h"
#include "particle/JavaFireworkParticle.h"
#include "gui/Screen.h"
#include "gui/Font.h"
#include "gui/screens/RenameMPLevelScreen.h"
#include "gui/screens/ConsoleScreen.h"
#include "sound/SoundEngine.h"
#endif
#include "../platform/CThread.h"
#include "../platform/input/Mouse.h"
#include "../AppPlatform.h"
#include "../Performance.h"
#include "../LicenseCodes.h"
#include "../util/PerfTimer.h"
#include "../util/PerfRenderer.h"
#include "player/input/MouseBuildInput.h"

#include "../world/Facing.h"

#include "../network/packet/PlaceBlockPacket.h"

#include "player/input/IInputHolder.h"
#ifndef STANDALONE_SERVER
#include "player/input/touchscreen/TouchscreenInput.h"

#include "player/input/ControllerTurnInput.h"
#include "player/input/XperiaPlayInput.h"

#endif

#include "player/input/MouseTurnInput.h"
#include "../world/entity/MobFactory.h"
#include "../world/level/MobSpawner.h"
#include "../util/Mth.h"
#include "../network/packet/InteractPacket.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/PrerenderTilesScreen.h"
#include "renderer/Textures.h"
#include "renderer/LevelRenderer.h"
#include "gui/screens/DeathScreen.h"
#endif

#include "../network/packet/RespawnPacket.h"
#include "IConfigListener.h"
#include "../world/entity/MobCategory.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/FurnaceScreen.h"
#endif
#include "../world/Difficulty.h"
#include "../server/ServerLevel.h"
#ifdef CREATORMODE
#include "../server/CreatorLevel.h"
#endif
#include "../world/level/dimension/Dimension.h"
#include "../network/packet/AdventureSettingsPacket.h"
#include "../network/packet/SetSpawnPositionPacket.h"
#include "../network/command/CommandServer.h"
#include "gamemode/CreatorMode.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/ArmorScreen.h"
#endif
#include "../world/level/levelgen/synth/ImprovedNoise.h"
#ifndef STANDALONE_SERVER
#include "renderer/tileentity/TileEntityRenderDispatcher.h"
#endif

#ifndef STANDALONE_SERVER
#include "renderer/ptexture/DynamicTexture.h"
#include "renderer/GameRenderer.h"
#include "renderer/ItemInHandRenderer.h"
#include "renderer/LevelRenderer.h"
#include "renderer/entity/EntityRenderDispatcher.h"
#include "gui/Screen.h"
#include "gui/Font.h"
#include "gui/screens/RenameMPLevelScreen.h"
#include "sound/SoundEngine.h"
#endif

static void checkGlError(const char* tag) {
#ifdef GLDEBUG
	while (1) {
        const int errCode = glGetError();
        if (errCode == GL_NO_ERROR) break;

		LOGE("################\nOpenGL-error @ %s : #%d\n", tag, errCode);
	}
#endif /*GLDEBUG*/
}

#ifndef STANDALONE_SERVER
static void initializeBiomeColorTables(Minecraft* minecraft) {
	if (!minecraft || !minecraft->platform()) {
		return;
	}

	TextureData grassTex = minecraft->platform()->loadTexture("misc/grasscolor.png", true);
	if (grassTex.data && grassTex.w == 256 && grassTex.h == 256) {
		GrassColor::init(reinterpret_cast<int*>(grassTex.data));
	}

	TextureData foliageTex = minecraft->platform()->loadTexture("misc/foliagecolor.png", true);
	if (foliageTex.data && foliageTex.w == 256 && foliageTex.h == 256) {
		FoliageColor::init(reinterpret_cast<int*>(foliageTex.data));
	}
}
#endif

/*static*/
const char* Minecraft::progressMessages[] = {
	"Locating server",
	"Building terrain",
	"Preparing",
	"Saving chunks"
};

int Minecraft::customDebugId = Minecraft::CDI_NONE;

#if defined(_MSC_VER)
	#pragma warning( disable : 4355 ) // 'this' pointer in initialization list which is perfectly legal
#endif

bool Minecraft::useAmbientOcclusion = false;

Minecraft* Minecraft::instance = NULL;

Minecraft::Minecraft()
:	user(NULL),
    storageSource(NULL),
	level(NULL),
	netherLevel(NULL),
	overworldLevel(NULL),
    pendingNativeDimension(-2),
    javaSession(NULL),
	player(NULL),
	cameraTargetPlayer(NULL),
	levelRenderer(NULL),
	gameRenderer(NULL),
#ifndef STANDALONE_SERVER
	particleEngine(NULL),
	_perfRenderer(NULL),
#endif
	_commandServer(NULL),
#ifndef STANDALONE_SERVER
	textures(NULL),
#endif
	lastTickTime(-1),
	lastTime(0),
	ticksSinceLastUpdate(0),
	gameMode(NULL),
	mouseGrabbed(true),
	missTime(0),
	pause(false),
	_running(false),
	timer(20),
#ifndef STANDALONE_SERVER
	gui(this),
#endif
	netCallback(NULL),
#ifndef STANDALONE_SERVER
	screen(NULL),
	font(NULL),
#endif
	screenMutex(false),
#ifndef STANDALONE_SERVER
	scheduledScreen(NULL),
	hasScheduledScreen(false),
	soundEngine(NULL),
#endif
	ticks(0),
	isGeneratingLevel(false),
	_hasSignaledGeneratingLevelFinished(true),
    _nativeLeavePending(false),
    _nativeLeaveRename(false),
	generateLevelThread(NULL),
	progressStagePercentage(0),
	progressStageStatusId(0),
	isLookingForMultiplayer(false),
	_licenseId(LicenseCodes::WAIT_PLATFORM_NOT_READY),
	inputHolder(0),
	_supportsNonTouchscreen(false),
#ifndef STANDALONE_SERVER
	screenChooser(this),
#endif
	width(1), height(1),
	//_respawnPlayerTicks(-1),
#ifdef __APPLE__
    _isSuperFast(false),
#endif
	_powerVr(false),
	commandPort(4711),
	reserved_d1(0),reserved_d2(0),
	reserved_f1(0),reserved_f2(0)
{
//#ifdef ANDROID

#if defined(NO_NETWORK)
    raknetInstance = new IRakNetInstance();
#else
	raknetInstance = new RakNetInstance();
#endif
#ifndef STANDALONE_SERVER
	soundEngine = new SoundEngine(20.0f);
	soundEngine->init(this, &options);
#endif
	//setupPieces();
	instance = this;
}

Minecraft::~Minecraft()
{
    stopJavaServer();
    while (isGeneratingLevel) CThread::sleep(1);
    delete generateLevelThread;
    generateLevelThread = NULL;
	saveNativeWorlds();
    if (level && level->isClientSide && !level->isJavaServerLevel()) {
        level->saveGame();
        level->getChunkSource()->saveAll(true);
    }
	delete netCallback;
	netCallback = NULL;
	closeNativeWorlds();
	delete raknetInstance;
#ifndef STANDALONE_SERVER
	delete levelRenderer;
	delete gameRenderer;
	delete particleEngine;

	delete soundEngine;
#endif
	delete gameMode;
#ifndef STANDALONE_SERVER
	delete font;
	delete textures;

	if (screen != NULL) {
		delete screen;
		screen = NULL;
	}
#endif

	//delete player;
	delete user;
	delete inputHolder;

	delete storageSource;
#ifndef STANDALONE_SERVER
	delete _perfRenderer;
#endif
	delete _commandServer;

	MobFactory::clearStaticTestMobs();
#ifndef STANDALONE_SERVER
	EntityRenderDispatcher::destroy();
#endif
    if (instance == this) instance = NULL;
}

// Only called by server
void Minecraft::selectLevel( const std::string& levelId, const std::string& levelName, const LevelSettings& settings )
{
    // Selecting an original offline world ends all Java connection-scoped state.
    stopJavaServer();
#if defined(CREATORMODE)
	level = new CreatorLevel(
#else
	level = new ServerLevel(
#endif
		storageSource->selectLevel(levelId, false),
		levelName,
		settings,
		settings.getGeneratorVersion());

	// note: settings is useless beyond this point, since it's
	//       either copied to LevelData (or LevelData read from file)
	setLevel(level, "Generating level");
	setIsCreativeMode(level->getLevelData()->getGameType() == GameType::Creative);
	_running = true;
}

void Minecraft::setLevel(Level* level, const std::string& message /* ="" */, LocalPlayer* forceInsertPlayer /* = NULL */) {
	cameraTargetPlayer = NULL;
	LOGI("Seed is %ld\n", level->getSeed());

	if (level != NULL) {
		level->raknetInstance = raknetInstance;
        gameMode->initLevel(level);

		if (!player && forceInsertPlayer)
		{
			player = forceInsertPlayer;
			if (!level->isClientSide || level->isJavaServerLevel()) player->resetPos(false);
			//level->addEntity(forceInsertPlayer);
		}
		else if (player != NULL) {
			if (!level->isClientSide || level->isJavaServerLevel()) player->resetPos(false);
			if (level != NULL) {
				level->addEntity(player);
			}
		}
		this->level = level;
		_hasSignaledGeneratingLevelFinished = false;
#ifdef STANDALONE_SERVER
		const bool threadedLevelCreation = false;
#else
		const bool threadedLevelCreation = true;
#endif

		if (threadedLevelCreation) {
			// Threaded
			// "Lock"
			isGeneratingLevel = true;
			generateLevelThread = new CThread(Minecraft::prepareLevel_tspawn, this);
		} else {
			// Non-threaded
			generateLevel("Currently not used", level);
		}
    } else {
        player = NULL;
    }

    this->lastTickTime = 0;
	this->_running = true;
}

void Minecraft::toggleDimension() {
	changeDimension(level->dimension->id == Dimension::NETHER ? 0 : Dimension::NETHER);
}

void Minecraft::requestDimension(Player* who, int targetDimension) {
    if (who && who != player) {
        if (auto* server = dynamic_cast<ServerSideNetworkHandler*>(netCallback)) server->queueDimension(who, targetDimension);
        return;
    }
    if (who && who == player && level && !level->isClientSide && !level->isJavaServerLevel() &&
        (level->players.size() == 1 || dynamic_cast<ServerSideNetworkHandler*>(netCallback)) &&
        who->level == level && !who->removed && who->health > 0 &&
        level->getEntity(who->entityId) == who)
        pendingNativeDimension = targetDimension;
}

void Minecraft::processPendingDimension() {
    if (pendingNativeDimension == -2) return;
    int destination = pendingNativeDimension;
    pendingNativeDimension = -2;
    changeDimension(destination);
}

bool Minecraft::loadNativePlayer() {
    if (!level || !player || level->isClientSide || level->isJavaServerLevel()) return false;
    bool saved = level->getLevelData()->getLoadedPlayerTag() != NULL || level->getLevelData()->playerDataVersion == 1;
    level->loadPlayer(player, true);
    if (player->dimension == Dimension::NETHER) {
        Level* target = getNativeDimension(Dimension::NETHER);
        if (target) attachNativeDimension(target, player->x, player->y-player->heightOffset, player->z, false);
    }
    return saved;
}

Level* Minecraft::getNativeDimension(int targetDimension) {
    if (!level || level->isClientSide || level->isJavaServerLevel()) return NULL;
    if (targetDimension != 0 && targetDimension != Dimension::NETHER) return NULL;
    if (!overworldLevel && level->dimension->id == 0) overworldLevel = level;
    if (targetDimension == 0) return overworldLevel;
    if (!netherLevel && overworldLevel) {
        LevelStorage* storage = overworldLevel->getLevelStorage()->createDimensionStorage(Dimension::NETHER);
        if (!storage) return NULL;
        LevelSettings settings(overworldLevel->getSeed(), overworldLevel->getLevelData()->getGameType());
        settings.setNativeNetherGenerationVersion(overworldLevel->getLevelData()->getNativeNetherGenerationVersion());
        settings.setHellScale(overworldLevel->getLevelData()->getHellScale());
        // The existing world Unlimited toggle governs both native dimensions.
        const int generator = overworldLevel->getLevelData()->getGeneratorVersion();
        netherLevel = new ServerLevel(storage, overworldLevel->getLevelData()->getLevelName(), settings,
            generator, Dimension::getNew(Dimension::NETHER));
        netherLevel->getLevelData()->setDimension(Dimension::NETHER);
        netherLevel->difficulty = overworldLevel->difficulty;
        netherLevel->loadEntities();
        if (auto* server = dynamic_cast<ServerSideNetworkHandler*>(netCallback)) server->registerLevel(netherLevel);
    }
    if (netherLevel && overworldLevel) {
        netherLevel->getLevelData()->setGameType(overworldLevel->getLevelData()->getGameType());
        netherLevel->getLevelData()->setKeepInventory(overworldLevel->getLevelData()->getKeepInventory());
        netherLevel->getLevelData()->setExperimentalGameplayFeatures(overworldLevel->getLevelData()->getExperimentalGameplayFeatures());
    }
    return netherLevel;
}

void Minecraft::attachNativeDimension(Level* target, float x, float y, float z, bool notifyCallback) {
    Level* source = level;
    target->getChunkAt(Mth::floor(x), Mth::floor(z));
    if (gameMode) gameMode->stopDestroyBlock();
    if (player->containerMenu) player->closeContainer();
    hitResult = HitResult();
    // Detach before changing coordinates: the source chunk uses the old slot.
    source->detachEntityForTransfer(player);

    player->level = target;
    player->dimension = target->dimension->id;
    player->removed = false;
    player->moveTo(x, y, z, player->yRot, player->xRot);
    player->xo = player->xOld = player->x;
    player->yo = player->yOld = player->y;
    player->zo = player->zOld = player->z;
    player->xd = player->yd = player->zd = 0;
    player->fallDistance = 0;
    target->addEntity(player);
    level = target;
    if (auto* server = dynamic_cast<ServerSideNetworkHandler*>(netCallback)) server->registerLevel(target);
    else target->raknetInstance = raknetInstance;
    if (gameMode) gameMode->initLevel(target);
#ifndef STANDALONE_SERVER
    if (levelRenderer) levelRenderer->setLevel(target);
    if (particleEngine) particleEngine->setLevel(target);
#endif
    cameraTargetPlayer = player;
    if (netCallback && notifyCallback) netCallback->levelGenerated(target);
    player->isInsidePortal = false;
    player->portalTime = 0;
    player->changingDimensionDelay = 10;
    pendingNativeDimension = -2;
}

void Minecraft::changeDimension(int targetDimension) {
    if (!level || !player || player->removed || player->health <= 0 || player->level != level ||
        level->getEntity(player->entityId) != player || level->isClientSide ||
        level->isJavaServerLevel() ||
        (level->players.size() != 1 && !dynamic_cast<ServerSideNetworkHandler*>(netCallback)) ||
        targetDimension == level->dimension->id) return;
    Level* target = getNativeDimension(targetDimension);
    if (!target) return;
    const float hellScale=overworldLevel->getLevelData()->getHellScale();
    const float scale = targetDimension == Dimension::NETHER ? 1.f/hellScale : hellScale;
    // Saved root data owns the scale; legacy saves retain their original 8:1.
    Vec3 arrival;
    Vec3 sourceArrival;
    const bool sourcePortal = PortalForcer::find(level, player->x, player->y-player->heightOffset, player->z, sourceArrival, 4);
    auto& links = overworldLevel->getLevelData()->nativePortalLinks;
    bool linked = false;
    float closest = 25.f;
    for (const auto& link : links) {
        const Vec3& from = targetDimension == Dimension::NETHER ? link.overworld : link.nether;
        const Vec3& to = targetDimension == Dimension::NETHER ? link.nether : link.overworld;
        const float distance = (from.x-player->x)*(from.x-player->x) +
            (from.y-(player->y-player->heightOffset))*(from.y-(player->y-player->heightOffset)) +
            (from.z-player->z)*(from.z-player->z);
        Vec3 candidate;
        if (sourcePortal && distance < closest && PortalForcer::find(target,to.x,to.y,to.z,candidate,3)) {
            closest=distance; arrival=candidate; linked=true;
        }
    }
    if (!linked && !PortalForcer::prepare(target, player->x * scale, player->y-player->heightOffset, player->z * scale, arrival)) return;
    if (sourcePortal && !linked && links.size()<4096) {
        LevelData::NativePortalLink link;
        link.overworld=targetDimension==Dimension::NETHER?sourceArrival:arrival;
        link.nether=targetDimension==Dimension::NETHER?arrival:sourceArrival;
        links.push_back(link);
    }
    attachNativeDimension(target, arrival.x, arrival.y, arrival.z);
#ifndef STANDALONE_SERVER
    // The first destination event precedes the next rendered frame. Rebase
    // attenuation now: the old Overworld listener is far from Nether coords.
    if (soundEngine) soundEngine->update(player, 1.f);
#endif
    target->playSound(player, "portal.travel", 1.f, 1.f);
    saveNativeWorlds();
}

void Minecraft::saveNativeWorlds() {
    if (!level || level->isJavaServerLevel() || level->isClientSide) return;
    Level* root = overworldLevel ? overworldLevel : level;
    if (netherLevel && netherLevel != root) {
        netherLevel->saveGame();
        netherLevel->getChunkSource()->saveAll(true);
    }
    if (player) {
        CompoundTag snapshot;
        player->saveWithoutId(&snapshot);
        root->getLevelData()->setPlayerTag(&snapshot);
        snapshot.deleteChildren();
    }
    root->saveGame();
    root->getChunkSource()->saveAll(true);
    // The root save is the authoritative local-player record even while that
    // player belongs exclusively to DIM-1. Never fake root list membership.
    if (player) {
        std::vector<Player*> local(1, player);
        root->getLevelStorage()->saveLevelData(*root->getLevelData(), &local);
    }
}

void Minecraft::closeNativeWorlds() {
    delete netCallback;
    netCallback = NULL;
#ifndef STANDALONE_SERVER
    if (levelRenderer) levelRenderer->setLevel(NULL);
    if (particleEngine) particleEngine->setLevel(NULL);
#endif
    std::set<Level*> worlds;
    if (level) worlds.insert(level);
    if (overworldLevel) worlds.insert(overworldLevel);
    if (netherLevel) worlds.insert(netherLevel);
    for (Level* world : worlds) {
        LevelStorage* storage = world->getLevelStorage();
        // Chunk cache destruction still accesses storage; destroy it last.
        delete world;
        storage->closeAll();
        delete storage;
    }
    level = overworldLevel = netherLevel = NULL;
    player = NULL;
    cameraTargetPlayer = NULL;
    pendingNativeDimension = -2;
}

void Minecraft::leaveGame(bool renameLevel /*=false*/)
{
    stopJavaServer();
    if (level && (isGeneratingLevel || !_hasSignaledGeneratingLevelFinished)) {
        if (level->isJavaServerLevel()) return;
        // The detached worker still owns the remote snapshot. Remember OK and
        // clean up after its atomic completion, without finalizing a cancelled
        // world or requiring the user to press the button a second time.
        if (isGeneratingLevel) {
            _nativeLeavePending = true;
            _nativeLeaveRename = renameLevel;
            return;
        }
    }
    _nativeLeavePending = false;
    if (generateLevelThread) {
        delete generateLevelThread;
        generateLevelThread = NULL;
    }
    _hasSignaledGeneratingLevelFinished = true;

isGeneratingLevel = false;
bool saveLevel = level && (!level->isClientSide || renameLevel);
	raknetInstance->disconnect();
	if (saveLevel) {
        // Native metadata/entities must be written before level destruction;
        // saving chunks alone loses the remaining weather timers on shutdown.
        if (!level->isJavaServerLevel()) {
            if (level->isClientSide) level->saveGame(); else saveNativeWorlds();
        }
		// If server or wanting to save level as client, save all unsaved chunks!
		level->getChunkSource()->saveAll(true);
	}

	LOGI("Clearing levels\n");

	cameraTargetPlayer = NULL;
#ifndef STANDALONE_SERVER
	if (levelRenderer) levelRenderer->setLevel(NULL);
	if (particleEngine) particleEngine->setLevel(NULL);
#endif
	LOGI("Erasing callback\n");
	delete netCallback;
	netCallback = NULL;

	LOGI("Erasing level\n");
	closeNativeWorlds();
	//delete player;
	player = NULL;
	cameraTargetPlayer = NULL;

	_running = false;
#ifndef STANDALONE_SERVER
	if (renameLevel) {
		setScreen(new RenameMPLevelScreen(LevelStorageSource::TempLevelId));
	}
	else
		screenChooser.setScreen(SCREEN_STARTMENU);
#endif
}

void Minecraft::prepareLevel(const std::string& title) {
    if(level && level->isJavaServerLevel())return;

	LOGI("status: 1\n");
	progressStageStatusId = 1;

	Stopwatch A, B, C, D;
	A.start();

	Stopwatch L;

	// Dont update lights if we load the level (ok, actually just with leveldata version=1.+(?))
	if (!level->isNew())
		level->setUpdateLights(false);

	const bool infiniteWorld = level->getLevelData()->getGeneratorVersion() == LGV_INFINITE;
	int chunkRadius = CHUNK_CACHE_WIDTH / 2;
	int Max = CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH;
	int pp = 0;
	for (int cx = infiniteWorld ? -chunkRadius : 0; cx < (infiniteWorld ? chunkRadius : CHUNK_CACHE_WIDTH); ++cx) {
        for (int cz = infiniteWorld ? -chunkRadius : 0; cz < (infiniteWorld ? chunkRadius : CHUNK_CACHE_WIDTH); ++cz) {
            progressStagePercentage = 100 * pp++ / Max;
			int x = cx * CHUNK_WIDTH + 8;
			int z = cz * CHUNK_WIDTH + 8;
            //printf("level generation progress %d\n", progressStagePercentage);
			B.start();
            level->getTile(x, 64, z);
			B.stop();
			L.start();
			if (level->isNew())
				while (level->updateLights())
					;
			L.stop();
        }
    }
	A.stop();
	level->setUpdateLights(true);

	C.start();
	for (int cx = infiniteWorld ? -chunkRadius : 0; cx < (infiniteWorld ? chunkRadius : CHUNK_CACHE_WIDTH); cx++)
	{
		for (int cz = infiniteWorld ? -chunkRadius : 0; cz < (infiniteWorld ? chunkRadius : CHUNK_CACHE_WIDTH); cz++)
		{
			LevelChunk* chunk = level->getChunk(cx, cz);
			if (chunk && !chunk->createdFromSave)
			{
				chunk->unsaved = false;
				chunk->clearUpdateMap();
			}
		}
	}
	C.stop();

	LOGI("status: 3\n");
	progressStageStatusId = 3;
	if (level->isClientSide && !level->isJavaServerLevel()) {
		// Native server spawn, terrain and persistence are server-owned.
		// Searching blank pending chunks locally cannot find a valid spawn.
	} else if (level->isNew()) {
		level->setInitialSpawn(); // @note: should obviously be called from Level itself
		level->saveLevelData();
		level->getChunkSource()->saveAll(false);
		level->saveGame();
	} else {
		level->saveLevelData();
		level->loadEntities();
	}

	progressStagePercentage = -1;
	progressStageStatusId = 2;
	LOGI("status: 2\n");

	D.start();
	level->prepare();
	D.stop();

	A.print("Generate level: ");
	L.print(" - light: ");
	B.print(" - getTl: ");
	C.print(" - clear: ");
	D.print(" - prepr: ");
	progressStageStatusId = 0;
}

void Minecraft::update() {
	//LOGI("Enter Update\n");

	if (Options::debugGl)
		LOGI(">>>>>>>>>>\n");

	TIMER_PUSH("root");

	//if (level) {
	//	LOGI("numplayers: %d\n", level->players.size());
	//	for (int i = 0; i < level->players.size(); ++i) {
	//		Player* p = level->players[i];
	//		bool inEnt = std::find(level->entities.begin(), level->entities.end(), p) != level->entities.end();
	//		LOGI("  %p, %d, %d - in? %d\n", p, p->entityId, p->owner.ToUint32(p->owner), inEnt);
	//	}
	//}

	if (pause && level != NULL) {
		float lastA = timer.a;
		timer.advanceTime();
		timer.a = lastA;
	} else {
		timer.advanceTime();
	}

	if (raknetInstance) {
		raknetInstance->runEvents(netCallback);
	}

	TIMER_PUSH("tick");
	int toTick = timer.ticks;
	for (int i = 0; i < toTick; ++i, ++ticks)
		tick(i, toTick-1);

	TIMER_POP_PUSH("updatelights");
	if (level && !isGeneratingLevel) {
		level->updateLights();
	}
	TIMER_POP();

	#ifndef STANDALONE_SERVER
		if (gameMode != NULL) gameMode->render(timer.a);
		TIMER_PUSH("sound");
		soundEngine->update(player, timer.a);
		TIMER_POP_PUSH("render");
		gameRenderer->render(timer.a);
		TIMER_POP();
	#else
	CThread::sleep(1);
	#endif
#ifndef STANDALONE_SERVER
	Multitouch::resetThisUpdate();
#endif
	TIMER_POP();
#ifndef STANDALONE_SERVER
	checkGlError("Update finished");

	if (options.renderDebug) {
#ifndef PLATFORM_DESKTOP
		if (!PerfTimer::enabled) {
			PerfTimer::reset();
			PerfTimer::enabled = true;
		}
		_perfRenderer->renderFpsMeter(1);
		checkGlError("render debug");
#endif
	} else {
		PerfTimer::enabled = false;
	}
#endif
    // No renderer/pathfinder/packet stack retains chunk views here. The
    // generation worker must be joined, not merely report its atomic flag.
    if(level&&NativeChunkLifetime::mayCollectAtFrameEnd(isGeneratingLevel,generateLevelThread!=NULL,_hasSignaledGeneratingLevelFinished)) {
#ifndef STANDALONE_SERVER
        if(auto* client=dynamic_cast<ClientSideNetworkHandler*>(netCallback))client->pruneChunkReceipts();
#endif
        level->collectRetiredChunks();
    }
	//LOGI("Exit Update\n");
}

void Minecraft::tick(int nTick, int maxTick) {
    if (_nativeLeavePending && !isGeneratingLevel) {
        const bool renameLevel = _nativeLeaveRename;
        leaveGame(renameLevel);
        return;
    }
#ifndef STANDALONE_SERVER
    updateJavaServer();
#endif
	if (missTime > 0) missTime--;
#ifndef STANDALONE_SERVER
	if (player) {
		const bool replaceJavaMenu=javaSession&&javaSession->spawned&&isLevelGenerated()&&javaDeathMayReplaceMenu(screen);
		if (player->health <= 0 && (!screen||replaceJavaMenu) && (!javaSession||javaSession->showDeathScreen)) {
			setScreen(new DeathScreen());
		}
	}
#endif
	TIMER_PUSH("gameMode");
	if (level && !pause) {
		gameMode->tick();
	}

	TIMER_POP_PUSH("commandServer");
	if (level && _commandServer) {
		_commandServer->tick();
	}

	TIMER_POP_PUSH("input");
	tickInput();
#ifndef STANDALONE_SERVER
	TIMER_POP_PUSH("gui");
	gui.tick();
#endif
	//
	// Ongoing level generation in a (perhaps) different thread. When it's
	// ready, _levelGenerated() is called once and any threads are deleted.
	//
	if (isGeneratingLevel) {
		return;
	} else if (!_hasSignaledGeneratingLevelFinished) {
		if (generateLevelThread) {
			delete generateLevelThread;
			generateLevelThread = NULL;
		}
		_levelGenerated();
	}

	//
	// Normal game loop, run before or efter level generation
	//
	if (level != NULL)
	{
		if (!pause) {
#ifndef STANDALONE_SERVER
			TIMER_POP_PUSH("gameRenderer");
			gameRenderer->tick(nTick, maxTick);

			TIMER_POP_PUSH("levelRenderer");
			levelRenderer->tick();
#endif
			level->difficulty = options.difficulty;
			if (level->isClientSide) level->difficulty = Difficulty::EASY;

			TIMER_POP_PUSH("level");
			level->tickEntities();
            if (!level->isClientSide && !level->isJavaServerLevel()) {
                Level* current = level;
                for (Level* world : {overworldLevel, netherLevel}) {
                    if (!world || world == current || world->players.empty()) continue;
                    world->difficulty = options.difficulty;
                    world->tick();
                    world->tickEntities();
                    world->updateLights();
                }
                if (auto* server = dynamic_cast<ServerSideNetworkHandler*>(netCallback)) server->processDimensionTransfers();
            }
            processPendingDimension();
#ifdef ANDROID
            if (level->isClientSide && !level->isJavaServerLevel() && player) {
                static unsigned lastNativeState = 0;
                const unsigned now = getTimeMs();
                if (now - lastNativeState >= 2000) {
                    lastNativeState = now;
                    const int px = Mth::floor(player->x), pz = Mth::floor(player->z);
                    ClientSideNetworkHandler* h = static_cast<ClientSideNetworkHandler*>(netCallback);
                    LOGI("Native movement state registered=%d inChunk=%d nearby=%d current=%d screen=%d input=%f,%f pos=%f,%f,%f\n",
                        level->getEntity(player->entityId) == player, player->inChunk,
                        level->hasChunksAt(px-32,0,pz-32,px+32,127,pz+32),
                        h && h->isChunkLoaded(px >> 4, pz >> 4), screen != NULL,
                        player->input ? player->input->xa : 0.f, player->input ? player->input->ya : 0.f,
                        player->x, player->y, player->z);
                }
            }
#endif
			level->tick();
#ifndef STANDALONE_SERVER
			TIMER_POP_PUSH("animateTick");
			if (player) {
				level->animateTick(Mth::floor(player->x), Mth::floor(player->y), Mth::floor(player->z));
			}
#endif
		}
	}
#ifndef STANDALONE_SERVER
	textures->loadAndBindTexture("terrain.png");
	if (!pause && !(screen && !screen->renderGameBehind())) {
		#if !defined(RPI)
			#ifdef __APPLE__
			if (isSuperFast())
			#endif
			{
			TIMER_POP_PUSH("textures");
            // Advance fire every simulation tick, even when catch-up skips the
            // GPU upload; leave the existing water catch-up behavior unchanged.
            textures->tick(nTick==maxTick,!level || !level->isJavaServerLevel(),nTick!=maxTick);
			}
		#endif
	}
	TIMER_POP_PUSH("particles");
	particleEngine->tick();
	if (screen) {
		screenMutex = true;
		screen->tick();
		screenMutex = false;
	}

	// @note: fix to keep "isPressed" and "isReleased" as long as necessary.
	//      Most likely keyboard and mouse could/should be reset here as well.
	Multitouch::reset();
#endif
	TIMER_POP();
}

class InputRAII {
public:
	~InputRAII() {
#ifndef STANDALONE_SERVER
		Mouse::reset();
		Keyboard::reset();
#endif
	}
};

void Minecraft::tickInput() {
#ifndef STANDALONE_SERVER
	InputRAII raiiInput;

	if (screen && !screen->passEvents) {
		screenMutex = true;
		screen->updateEvents();
		//screen->updateSetScreen();
		screenMutex = false;
		if (hasScheduledScreen) {
			setScreen(scheduledScreen);
			scheduledScreen = NULL;
			hasScheduledScreen = false;
		}
		return;
	}

	if (!player) {
		return;
	}

#ifdef RPI
	bool mouseDiggable = true;
	bool allowGuiClicks = !mouseGrabbed;
#else
	bool mouseDiggable = !gui.isInside(Mouse::getX(), Mouse::getY());
	bool allowGuiClicks = true;
#ifdef PLATFORM_DESKTOP
    // Captured mouse coordinates are an unbounded look cursor, not HUD touches.
    // A world click must not also select whichever hotbar slot it passes over.
    if (mouseGrabbed && !useTouchscreen()) {
        mouseDiggable = true;
        allowGuiClicks = false;
    }
#endif
#endif

	TIMER_PUSH("mouse");
	while (Mouse::next()) {
		//if (Mouse::getButtonState(MouseAction::ACTION_LEFT))
		//	LOGI("mouse-down-at: %d, %d\n", Mouse::getX(), Mouse::getY());
        	int passedTime = getTimeMs() - lastTickTime;
        	if (passedTime > 200) continue; // @note: As long Mouse::clear CLEARS the whole buffer, it's safe to break here
		// But since it might be rewritten anyway (and hopefully there aren't a lot of messages, we just continue.

		const MouseAction& e = Mouse::getEvent();

#ifdef RPI // If clicked when not having focus, get focus @keyboard
		if (!mouseGrabbed) {
			if (!screen && e.data == MouseAction::DATA_DOWN) {
				grabMouse();
			}
		}
#endif

		if (allowGuiClicks && e.action == MouseAction::ACTION_LEFT && e.data == MouseAction::DATA_DOWN) {
			gui.handleClick(MouseAction::ACTION_LEFT, e.x, e.y);
		}

		if (e.action == MouseAction::ACTION_WHEEL) {
			Inventory* v = player->inventory;

			int numSlots = gui.getItemBarSelectionSize();
			if (numSlots <= 0) continue;

			int slot = (v->selected - e.dy + numSlots) % numSlots;
			v->selectSlot(slot);
		}
		/*
		if (mouseDiggable && options.useMouseForDigging) {
			if (Mouse::getEventButton() == MouseAction::ACTION_LEFT && Mouse::getEventButtonState()) {
				handleMouseClick(MouseAction::ACTION_LEFT);
				lastClickTick = ticks;
			}
			if (Mouse::getEventButton() == MouseAction::ACTION_RIGHT && Mouse::getEventButtonState()) {
				handleMouseClick(MouseAction::ACTION_RIGHT);
				lastClickTick = ticks;
			}
		}
		*/
	}

	TIMER_POP_PUSH("keyboard");
	while (Keyboard::next()) {
		int key = Keyboard::getEventKey();
		bool isPressed = (Keyboard::getEventKeyState() == KeyboardAction::KEYDOWN);
		player->setKey(key, isPressed);

		if (isPressed) {
			gui.handleKeyPressed(key);

			#if defined(WIN32) || defined(RPI) || defined(ANDROID) || defined (PLATFORM_DESKTOP)//|| defined(_DEBUG) || defined(DEBUG)
				for (int slot = 0; slot < 9; ++slot) {
                    if (key != options.keyHotbar[slot].key || !key) continue;
                    int digit = slot + 1;

					if (slot >= 0 && slot < gui.getNumSlots())
						player->inventory->selectSlot(slot);

					#if defined(WIN32)
						if (digit >= 1 && GetAsyncKeyState(VK_CONTROL) < 0) {
							// Set adventure settings here!
							AdventureSettingsPacket p(level->adventureSettings);
							p.toggle((AdventureSettingsPacket::Flags)(1 << slot));
							p.fillIn(level->adventureSettings);
							raknetInstance->send(p);
						}
						if (digit == 0) {
							Pos pos((int)player->x, (int)player->y-1, (int)player->z);
							SetSpawnPositionPacket p(pos);
							raknetInstance->send(p);
						}
					#endif
				}
			#endif
			#if defined(PLATFORM_DESKTOP) || defined(ANDROID)
				if (!screen && javaSession && key && key == options.keySwapOffhand.key)
                    javaSession->connection.send("{\"type\":\"swap_offhand\"}");
                if (key && key == options.keyBuild.key) {
					screenChooser.setScreen(SCREEN_BLOCKSELECTION);
				}
				if (!screen && key && key == options.keyChat.key && level) {
					setScreen(new ConsoleScreen());
				}
				if ((!screen && key && key == options.keyReleaseMouse.key) || key == 250) {
					releaseMouse();
				}

				if (key && key == options.keyPerspective.key) {
					options.thirdPersonView = !options.thirdPersonView;
					/*
					ImprovedNoise noise;
					for (int i = 0; i < 16; ++i)
						printf("%d\t%f\n", i, noise.grad2(i, 3, 8));
					*/
				}
			#endif
			if (!screen && key && key == options.keyFog.key) options.viewDistance = (options.viewDistance + 1) % 4;
			#if defined(WIN32)
				if (key == Keyboard::KEY_F && level && !level->isClientSide) {
					options.isFlying = !options.isFlying;
					player->noPhysics = options.isFlying;
				}


				if (key == Keyboard::KEY_L)
					options.viewDistance = (options.viewDistance + 1) % 4;

				if (key == Keyboard::KEY_U && level && !level->isClientSide) {
					onGraphicsReset();
					player->heal(100);
				}

				if ((key == Keyboard::KEY_B || key == 108) && level && !level->isClientSide) // Local world only
					setIsCreativeMode(!isCreativeMode());

				if (key == Keyboard::KEY_P && level && !level->isClientSide) // Local world only
					level->setTime( level->getTime() + 1000);

				if (key == Keyboard::KEY_G) {
					setScreen(new ArmorScreen());
					/*
					std::vector<AABB>& boxs = level->getCubes(NULL, AABB(128.1f, 73, 128.1f, 128.9f, 74.9f, 128.9f));
					LOGI("boxes: %d\n", (int)boxs.size());
					*/
				}

				if (key == Keyboard::KEY_Y) {
					textures->reloadAll();
					player->hurtTo(2);
				}
				if (key == Keyboard::KEY_Z || key == 108) {
					for (int i = 0; i < 1; ++i) {
						Mob* mob = NULL;
						int forceId = 0;//MobTypes::Sheep;

						int types[] = {
							MobTypes::Sheep,
							MobTypes::Pig,
							MobTypes::Chicken,
							MobTypes::Cow,
						};

						int mobType = (forceId > 0)? forceId : types[Mth::random(sizeof(types) / sizeof(int))];
						mob = MobFactory::CreateMob(mobType, level);

						//((Animal*)mob)->setAge(-1000);
						float dx = 4 - 8 * Mth::random() + 4 * Mth::sin(Mth::DEGRAD * player->yRot);
						float dz = 4 - 8 * Mth::random() + 4 * Mth::cos(Mth::DEGRAD * player->yRot);
						if (mob && !MobSpawner::addMob(level, mob, player->x + dx, player->y, player->z + dz, Mth::random()*360, 0, true))
							delete mob;
					}
				}

				if (key == Keyboard::KEY_X) {
					const EntityList& entities = level->getAllEntities();
					for (int i = entities.size()-1; i >= 0; --i) {
						Entity* e = entities[i];
						if (!e->isPlayer())
							level->removeEntity(e);
					}
				}

				if (key == Keyboard::KEY_C /*|| key == 4*/) {
					player->inventory->clearInventoryWithDefault();
					// @todo: Add saving here for benchmarking
				}
				if (key == Keyboard::KEY_H) {
					setScreen( new PrerenderTilesScreen() );
				}

				if (key == Keyboard::KEY_O) {
					for (int i = Inventory::MAX_SELECTION_SIZE; i < player->inventory->getContainerSize(); ++i)
						if (player->inventory->getItem(i))
							{ if(player->nativeTransactionsEnabled())player->nativeDropSlot(i);else player->inventory->dropSlot(i,false); }
				}
				if (key == Keyboard::KEY_F3) {
					options.renderDebug = !options.renderDebug;
				}
				if (key == Keyboard::KEY_M) {
					options.difficulty = (options.difficulty == Difficulty::PEACEFUL)?
						Difficulty::NORMAL : Difficulty::PEACEFUL;
					//setIsCreativeMode( !isCreativeMode() );
				}

				if (options.renderDebug) {
					if (key >= '0' && key <= '9') {
						_perfRenderer->debugFpsMeterKeyPress(key - '0');
					}
				}
			#endif

			#if !defined(PLATFORM_DESKTOP) && !defined(ANDROID)
				if (key == 82)
					pauseGame(false);
			#else
				if ((key && key == options.keyPause.key) || key == ControllerKeys::Pause)
					pauseGame(false);
			#endif

			#ifndef OPENGL_ES
				if (key == Keyboard::KEY_P) {
					static bool isWireFrame = false;
					isWireFrame = !isWireFrame;
					glPolygonMode(GL_FRONT, isWireFrame? GL_LINE : GL_FILL);
					//glPolygonMode(GL_BACK, isWireFrame? GL_LINE : GL_FILL);
				}
			#endif
		}
		#ifdef WIN32
			if (key == Keyboard::KEY_M) {
				for (int i = 0; i < 5 * SharedConstants::TicksPerSecond; ++i)
					level->tick();
			}
		#endif
	}

	TIMER_POP_PUSH("handlemouse");

	static bool prevMouseDownLeft = false;
    bool removeIntent = false;

	if (useTouchscreen()) {
		// Touch: gesture recognizer classifies the action type (turn/destroy/build)
		BuildActionIntention bai;
		if (inputHolder && inputHolder->getBuildInput()->tickBuild(player, &bai)) {
            removeIntent = bai.isRemove();
			handleBuildAction(&bai);
		}
	}
    {
        // Keyboard/controller actions also work while the native touch UI stays enabled.
		// Desktop: left mouse = destroy/attack
		if ((!useTouchscreen() && Mouse::isButtonDown(MouseAction::ACTION_LEFT)) || ((options.keyDestroy.key && Keyboard::isKeyDown(options.keyDestroy.key)) || Keyboard::isKeyDown(ControllerKeys::Attack))) {
            removeIntent = true;
			auto baiFlags = BuildActionIntention::BAI_REMOVE | BuildActionIntention::BAI_ATTACK;

			if (!prevMouseDownLeft) baiFlags |= BuildActionIntention::BAI_FIRSTREMOVE;

			BuildActionIntention bai(baiFlags);
			handleBuildAction(&bai);
		}

		prevMouseDownLeft = (!useTouchscreen() && Mouse::isButtonDown(MouseAction::ACTION_LEFT)) || ((options.keyDestroy.key && Keyboard::isKeyDown(options.keyDestroy.key)) || Keyboard::isKeyDown(ControllerKeys::Attack));

		// Build and use/interact is on same button
		// USPESHNO spizheno
		static int buildHoldTicks = 0;
		if ((!useTouchscreen() && Mouse::isButtonDown(MouseAction::ACTION_RIGHT)) || ((options.keyUse.key && Keyboard::isKeyDown(options.keyUse.key)) || Keyboard::isKeyDown(ControllerKeys::Use))) {
			if (javaSession) {
				// Java retries held use every four ticks, never during an
				// active charge. Reissuing Use while charging can release
				// and restart server-owned weapon use on every native tick.
				if (buildHoldTicks == 0 && !javaSession->itemUseActive) {
					BuildActionIntention bai(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_INTERACT);
					handleBuildAction(&bai);
				}
				buildHoldTicks = (buildHoldTicks + 1) % 4;
			} else {
			BuildActionIntention bai(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_INTERACT);
			handleBuildAction(&bai);
			if (buildHoldTicks >= 5) buildHoldTicks = 0;

			if (++buildHoldTicks == 1) {
				BuildActionIntention bai(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_INTERACT);
				handleBuildAction(&bai);
			}
			}
		} else {
			buildHoldTicks = 0;
		}
	}

    // Java mining is a held action. End it on mouse/key/finger release rather
    // than leaving the networking client mining until a menu is opened.
    if (level && level->isJavaServerLevel() && !removeIntent)
        gameMode->stopDestroyBlock();

	lastTickTime = getTimeMs();

	// we have (hopefully) handled the keyboard & mouse queue and it
	// can now be emptied. If wanted, the reset could be changed to:
	// index -= numRead; // then this code doesn't have to be placed here
	// + it prepares for tick not handling all or any events.
	// update: RAII'ing instead, see above
	//Keyboard::reset();
	//Mouse::reset();

	TIMER_POP();
#endif
}

void Minecraft::handleBuildAction(BuildActionIntention* action) {
#ifndef STANDALONE_SERVER
    if(player && player->nativeTransactionsEnabled())player->nativeFlushHotbar();
    // Java piercing weapons jab along the server's authoritative ray, including
    // empty air. They use STAB rather than a legacy single-entity attack packet.
    if(javaSession && javaSession->attackPiercing && action->isAttack()) {
        if(javaSession->attackStrength+0.000001 >= javaSession->attackMinCharge) {
            player->swing();
            javaSession->connection.send("{\"type\":\"attack\",\"entity_id\":-1}");
        }
        return;
    }
	if (action->isRemove()) {
		if (missTime > 0) return;
		player->swing();
	}
	if(player->isUsingItem())
		return;
    // Touch mining carries INTERACT as well as REMOVE. Java must keep those
    // gestures exclusive so a held mine cannot also use an item or entity.
    const bool mayInteract = action->isInteract() && !(javaSession && action->isRemove());
    bool mayUse = true;

	if (!hitResult.isHit()) {
		if (action->isRemove() && !gameMode->isCreativeType()) {
			missTime = 10;
		}
    } else if (hitResult.type == ENTITY) {
        if (action->isAttack()) {
			player->swing();
			//LOGI("attacking!\n");
			InteractPacket packet(InteractPacket::Attack, player->entityId, hitResult.entity->entityId);
			if(!javaSession)raknetInstance->send(packet);
            gameMode->attack(player, hitResult.entity);
		} else if (mayInteract) {
			if (hitResult.entity->interactPreventDefault())
				mayUse = false;
			//LOGI("interacting!\n");
			InteractPacket packet(InteractPacket::Interact, player->entityId, hitResult.entity->entityId);
			if(!javaSession)raknetInstance->send(packet);
            gameMode->interact(player, hitResult.entity);
            // Java use already resolves entity/block/item fallback in Rust.
            if(javaSession)mayUse=false;
        }
    } else if (hitResult.type == TILE) {
		int x = hitResult.x;
        int y = hitResult.y;
        int z = hitResult.z;
        int face = hitResult.f;

		int oldTileId = level->getTile(x, y, z);
        Tile* oldTile = Tile::tiles[oldTileId];

		//bool tryDestroyBlock = false;

		if (action->isRemove()) {
			if (!oldTile)
				return;

			//LOGI("tile: %s - %d, %d, %d. b: %f - %f\n", oldTile->getDescriptionId().c_str(), x, y, z, oldTile->getBrightness(level, x, y, z), oldTile->getBrightness(level, x, y+1, z));
            level->extinguishFire(x, y, z, hitResult.f);

			if (action->isFirstRemove()) {
				gameMode->startDestroyBlock(x, y, z, hitResult.f);
			} else {
				gameMode->continueDestroyBlock(x, y, z, hitResult.f);
			}

			particleEngine->crack(x, y, z, hitResult.f);
			player->swing();
        }
		else {
			ItemInstance* item = player->inventory->getSelected();
 			if (gameMode->useItemOn(player, level, item, x, y, z, face, hitResult.pos)) {
			    mayUse = false;
			    player->swing();
			#ifdef RPI
				} else if (item && item->id == ((Item*)Item::sword_iron)->id) {
					player->swing();
			#endif
			}
			if (item && item->count <= 0) {
				player->inventory->clearSlot(player->inventory->selected);
			}
			//} else if (item && item->count != oldCount) {
			//	  gameRenderer->itemInHandRenderer->itemPlaced();
			//}
		}
	}
	if (mayUse && mayInteract) {
		ItemInstance* item = player->inventory->getSelected();
		if ((item || level->isJavaServerLevel()) && !player->isUsingItem()) {
			if (gameMode->useItem(player, level, item)) {
				gameRenderer->itemInHandRenderer->itemUsed();
			}
			if (item && item->count <= 0) {
				player->inventory->clearSlot(player->inventory->selected);
			}
		}
	}
#endif
}

bool Minecraft::isOnlineClient()
{
    return (level != NULL && level->isClientSide);
}

bool Minecraft::isOnline()
{
	return netCallback != NULL;
}

void Minecraft::pauseGame(bool isBackPaused) {
#ifndef STANDALONE_SERVER
	if (screen != NULL) return;
	screenChooser.setScreen(isBackPaused? SCREEN_PAUSEPREV : SCREEN_PAUSE);
#endif
}
void Minecraft::gameLostFocus() {
#ifndef STANDALONE_SERVER
	if(screen != NULL) {
		screen->lostFocus();
	}
#endif
}


void Minecraft::setScreen( Screen* screen )
{
#ifndef	STANDALONE_SERVER
 if(dynamic_cast<ChatScreen*>(screen)){delete screen;screen=new ConsoleScreen();}
	Mouse::reset();
	Multitouch::reset();
	Multitouch::resetThisUpdate();
    if(inputHolder)if(auto* touch=dynamic_cast<UnifiedTurnBuild*>(inputHolder->getBuildInput()))touch->cancelJavaTaps();

	if (screenMutex) {
		hasScheduledScreen = true;
		scheduledScreen = screen;
		return;
	}

	if (screen != NULL && screen->isErrorScreen())
		return;
	if (screen == NULL && level == NULL)
		screen = screenChooser.createScreen(SCREEN_STARTMENU);

	if (this->screen != NULL) {
		this->screen->removed();
		delete this->screen;
	}

	this->screen = screen;
	if (screen != NULL) {
		releaseMouse();
		//ScreenSizeCalculator ssc = new ScreenSizeCalculator(options, width, height);
		int screenWidth = (int)(width * Gui::InvGuiScale); //ssc.getWidth();
		int screenHeight = (int)(height * Gui::InvGuiScale); //ssc.getHeight();
		screen->init(this, screenWidth, screenHeight);

		if (screen->isInGameScreen() && level && !level->isJavaServerLevel()) {
            if (!level->isClientSide) saveNativeWorlds();
            else { level->saveLevelData(); level->saveGame(); }
        }

		//noRender = false;
	} else {
		grabMouse();
	}
#endif
}

void Minecraft::grabMouse()
{
#ifndef STANDALONE_SERVER
	if (mouseGrabbed) return;
	mouseGrabbed = true;
	mouseHandler.grab();
	//setScreen(NULL);
#endif
}

void Minecraft::releaseMouse()
{
#ifndef STANDALONE_SERVER
	if (!mouseGrabbed) {
		return;
	}
	if (player) {
		player->releaseAllKeys();
	}
	mouseGrabbed = false;
	mouseHandler.release();
#endif
}

bool Minecraft::useTouchscreen() {
#ifdef RPI
	return false;
#endif
	return options.useTouchScreen || !_supportsNonTouchscreen;
}
bool Minecraft::supportNonTouchScreen() {
	return _supportsNonTouchscreen;
}
void Minecraft::init()
{
	options.minecraft = this;
#ifndef STANDALONE_SERVER
    if (soundEngine) soundEngine->initPlatformSounds();
#ifdef PLATFORM_DESKTOP
	// A desktop can provide mouse/keyboard alongside an optional touch UI.
	// Touch capability must not force every desktop into touch-only input.
	_supportsNonTouchscreen = true;
#else
	_supportsNonTouchscreen = !platform()->supportsTouchscreen();
#endif
#endif
	options.initDefaultValues();
#ifndef STANDALONE_SERVER
	checkGlError("Init enter");

	LOGI("IS TOUCHSCREEN? %d\n", options.useTouchScreen);

	textures = new Textures(&options, platform());
	initializeBiomeColorTables(this);
	textures->addDynamicTexture(new WaterTexture());
	textures->addDynamicTexture(new WaterSideTexture());
    for(int layer=0;layer<2;++layer) {
        const std::string path=std::string("environment/fire_")+char('0'+layer)+".png";
        const TextureId id=textures->loadTexture(path);
        const TextureData* image=textures->getTemporaryTextureData(id);
        if(image && image->format==TEXF_UNCOMPRESSED_8888) {
            FireTexture* animation=new FireTexture(layer,image->data,image->w,image->h);
            if(animation->valid())textures->addDynamicTexture(animation);else delete animation;
        }
    }
	gui.texturesLoaded(textures);

	levelRenderer = new LevelRenderer(this);
	gameRenderer = new GameRenderer(this);
	particleEngine = new ParticleEngine(level, textures);

	// Platform specific initialization here
	font = new Font(&options, "font/default8.png", textures);

	_perfRenderer = new PerfRenderer(this, font);

	checkGlError("Init complete");
#endif

	user = new User("TestUser", "");
	setIsCreativeMode(false); // false means it's Survival Mode
#ifndef STANDALONE_SERVER
	reloadOptions();
#endif

}

void Minecraft::setSize(int w, int h) {
#ifndef STANDALONE_SERVER
    transformResolution(&w, &h);

	width  = w;
	height = h;

	// determine gui scale, optionally overriding auto
	if (options.guiScale != 0) {
		// manual selection: 1->small, 2->normal, 3->large, 4->larger
		switch (options.guiScale) {
		case 1: Gui::GuiScale = 2.0f; break;
		case 2: Gui::GuiScale = 3.0f; break;
		case 3: Gui::GuiScale = 4.0f; break;
		case 4: Gui::GuiScale = 5.0f; break; // bigger than large
		default: Gui::GuiScale = 1.0f; break; // auto
		}
	} else {
		// auto compute from resolution
		if (width >= 1000) {
        #ifdef __APPLE__
            Gui::GuiScale = (width > 2000)? 8.0f : 4.0f;
        #else
            Gui::GuiScale = 4.0f;
        #endif
    }
		else if (width >= 800) {
#ifdef __APPLE__
        Gui::GuiScale = 4.0f;
#else
		Gui::GuiScale = 3.0f;
#endif
    }
		else if (width >= 400)
			Gui::GuiScale = 2.0f;
		else
			Gui::GuiScale = 1.0f;
	}

	Gui::InvGuiScale = 1.0f / Gui::GuiScale;
	int screenWidth  = (int)(width  * Gui::InvGuiScale);
	int screenHeight = (int)(height * Gui::InvGuiScale);

	if (platform()) {
		float touchScalePercent = options.getProgressValue(&Options::Option::PIXELS_PER_MILLIMETER);
		float basePixelsPerMillimeter = platform()->getPixelsPerMillimeter();
		float pixelsPerMillimeter = basePixelsPerMillimeter * (0.25f + (touchScalePercent / 100.0f) * 1.75f);
		pixelCalc.setPixelsPerMillimeter(pixelsPerMillimeter);
		pixelCalcUi.setPixelsPerMillimeter(pixelsPerMillimeter * Gui::InvGuiScale);
	}

	Config config = createConfig(this);
	gui.onConfigChanged(config);

	if (screen)
		screen->setSize(screenWidth, screenHeight);

	if (inputHolder)
		inputHolder->onConfigChanged(config);
	//LOGI("Setting size: %d, %d: %f\n", width, height, Gui::InvGuiScale);

#ifdef WIN32
	char resbuf[128];
	sprintf(resbuf, "            %d x %d @ scale %.2f", width, height, Gui::GuiScale);
	//gui.addMessage(resbuf);
#endif
#endif /* STANDALONE_SERVER */
}

void Minecraft::reloadOptions() {
	options.update();
	options.save();
	bool wasTouchscreen = options.useTouchScreen;
	options.useTouchScreen = useTouchscreen();
	options.save();

	if ((wasTouchscreen != options.useTouchScreen) || (inputHolder == 0))
		_reloadInput();

	user->name = options.username;

	LOGI("Reloading-options\n");

    // @todo @fix Android and iOS behaves a bit differently when leaving
    //            an options screen (Android recreates OpenGL surface)
    setSize(width, height);
}

void Minecraft::_reloadInput() {
#ifndef STANDALONE_SERVER
	delete inputHolder;

#ifdef PLATFORM_DESKTOP
	const bool useTouchHolder = false;
#else
	const bool useTouchHolder = useTouchscreen();
#endif
	if (useTouchHolder) {
		if (options.useClassicControls) {
			inputHolder = new TouchInputHolder(this, &options, true);
		} else {
			inputHolder = new TouchInputHolder(this, &options);
		}
	} else {
		#if defined(ANDROID) || defined(__APPLE__)
			inputHolder = new CustomInputHolder(
				new XperiaPlayInput(&options),
				new ControllerTurnInput(2, ControllerTurnInput::MODE_DELTA),
				new IBuildInput());
		#else
			inputHolder = new CustomInputHolder(
				new KeyboardInput(&options),
				new MouseTurnInput(MouseTurnInput::MODE_DELTA, width/2, height/2),
				new MouseBuildInput());
		#endif
	}

	mouseHandler.setTurnInput(inputHolder->getTurnInput());
	if (level && player) {
		player->input = inputHolder->getMoveInput();
	}
#endif
}


//
// Multiplayer
//
void Minecraft::locateMultiplayer() {
    if(isLookingForMultiplayer&&netCallback)return;
    delete netCallback;netCallback=NULL;
	isLookingForMultiplayer = true;

	raknetInstance->pingForHosts(19132);
	netCallback = new ClientSideNetworkHandler(this, raknetInstance);
}

void Minecraft::cancelLocateMultiplayer() {
	isLookingForMultiplayer = false;

	raknetInstance->stopPingForHosts();

	delete netCallback;
	netCallback = NULL;
}

bool Minecraft::joinMultiplayer( const PingedCompatibleServer& server )
{
	if (isLookingForMultiplayer && netCallback) {
		isLookingForMultiplayer = false;
		ClientSideNetworkHandler* handler = dynamic_cast<ClientSideNetworkHandler*>(netCallback);
        if (!handler) return false;
        handler->beginJoin();
        const bool started = raknetInstance->connect(server.address.ToString(false), server.address.GetPort());
        if (!started) handler->cancelJoin();
        return started;
	}
	return false;
}

void Minecraft::hostMultiplayer(int port) {
    // Tear down last instance
    raknetInstance->disconnect();
    delete netCallback;
    netCallback = NULL;

#if !defined(NO_NETWORK)
	netCallback = new ServerSideNetworkHandler(this, raknetInstance);
    #ifdef STANDALONE_SERVER
        raknetInstance->host(user->name, port, 16);
    #else
        raknetInstance->host(user->name, port);
    #endif
#endif
}

//
// Level generation
//
/*static*/

void* Minecraft::prepareLevel_tspawn(void *p_param)
{
	Minecraft* mc = (Minecraft*) p_param;
	mc->generateLevel("Currently not used", mc->level);
	return 0;
}

void Minecraft::generateLevel( const std::string& message, Level* level )
{
	Stopwatch s;
	s.start();
	prepareLevel(message);
	s.stop();
	s.print("Level generated: ");

	// "Unlock"
	isGeneratingLevel = false;
}

void Minecraft::_levelGenerated()
{
#ifndef STANDALONE_SERVER
	if (player == NULL) {
		player = (LocalPlayer*) gameMode->createPlayer(level);
		gameMode->initPlayer(player);
	}

	if (player) {
		player->input = inputHolder->getMoveInput();
	}

	if (levelRenderer != NULL) levelRenderer->setLevel(level);
	if (particleEngine != NULL) particleEngine->setLevel(level);

	gameMode->adjustPlayer(player);
	gui.onLevelGenerated();
#endif

	if (!level->isClientSide && !level->isJavaServerLevel()) level->validateSpawn();
	const bool hadSavedPlayerData = !level->isClientSide && !level->isJavaServerLevel() ? loadNativePlayer() : false;
	if (level->isClientSide && !level->isJavaServerLevel() && player &&
		level->getEntity(player->entityId) != player) level->addEntity(player);

	// If we are client side, we trust the server to have given us a correct position.
	// For local saved worlds, also trust the stored player position instead of always
	// running collision-based resetPos(), which can shove underground saves upward
	// while chunks/collision are still settling during load.
	if (player && !level->isClientSide && !hadSavedPlayerData) {
		player->resetPos(false);
	}

	this->cameraTargetPlayer = player;

	if (raknetInstance->isServer())
		raknetInstance->announceServer(user->name);

	if (netCallback) {
		netCallback->levelGenerated(level);
	}

#if defined(WIN32) || defined(RPI)
	if (_commandServer) {
		delete _commandServer;
	}
	_commandServer = new CommandServer(this);
	_commandServer->init(commandPort);
#endif

	// Hack to (hopefully) get the players to show (note: in LevelListener
	// instead, since adding yourself always generates a entityAdded)
	//EntityRenderDispatcher::getInstance()->onGraphicsReset();
	_hasSignaledGeneratingLevelFinished = true;
}

Player* Minecraft::respawnPlayer(int playerId) {
	for (unsigned int i = 0; i < level->players.size(); ++i) {
		if (level->players[i]->entityId == playerId) {
			resetPlayer(level->players[i]);
			return level->players[i];
		}
	}
	return NULL;
}

void Minecraft::resetPlayer(Player* player) {
    if (player == this->player && !level->isClientSide && !level->isJavaServerLevel() &&
        !level->dimension->mayRespawn()) {
        Level* home = getNativeDimension(0);
        if (home) {
            Pos spawn = home->getSharedSpawnPos();
            attachNativeDimension(home, spawn.x+.5f, spawn.y+1.f, spawn.z+.5f);
        }
    }
	level->validateSpawn();
	player->reset();

	Pos p;
	if(player->hasRespawnPosition() && (level->isJavaServerLevel() || level->dimension->mayRespawn())) {
		p = player->getRespawnPosition();
	}
	else {
		p = level->getSharedSpawnPos();
	}
	player->setPos((float)p.x + 0.5f, (float)p.y + 1.0f, (float)p.z + 0.5f);
	player->resetPos(true);
    if (!level->isClientSide && !level->isJavaServerLevel()) {
        level->detachEntityForTransfer(player);
        player->removed = false;
        level->addEntity(player);
        player->isInsidePortal = false;
        player->portalTime = 0;
        player->changingDimensionDelay = 10;
    }

	if (isCreativeMode())
		player->inventory->clearInventoryWithDefault();
}

void Minecraft::respawnPlayer() {
	// RESET THE FRACKING PLAYER HERE
	//bool slowCheck = false;
	//for (int i = 0; i < level->entities.size(); ++i)
	//	if (level->entities[i] == player) slowCheck = true;
	//
	//LOGI("Has entity? %d, %d\n", level->getEntity(player->entityId), slowCheck);

	resetPlayer(player);

	// tell server (or other client) that we re-spawned
	RespawnPacket packet(player);
	player->level->raknetInstance->send(packet);
}

void Minecraft::onGraphicsReset()
{
#ifndef STANDALONE_SERVER
	textures->clear();
 javaPackFontRuntime().graphicsReset(font);
 if(javaSession){javaSession->pendingSkins.clear();for(const auto& entry:javaSession->cachedSkins)javaSession->pendingSkins.push_back(entry.second);}

	font->onGraphicsReset();
	gui.onGraphicsReset();

	if (levelRenderer) levelRenderer->onGraphicsReset();
	if (gameRenderer) gameRenderer->onGraphicsReset();

	EntityRenderDispatcher::getInstance()->onGraphicsReset();
	TileEntityRenderDispatcher::getInstance()->onGraphicsReset();
#endif
}

int Minecraft::getProgressStatusId() {
	return progressStageStatusId;
}

const char* Minecraft::getProgressMessage()
{
	return progressMessages[progressStageStatusId];
}

bool Minecraft::isLevelGenerated()
{
	// A generation worker may finish between ticks. Rendering must wait until
	// _levelGenerated has attached the renderer and camera on the main thread.
	return level != NULL && !isGeneratingLevel && _hasSignaledGeneratingLevelFinished;
}

LevelStorageSource* Minecraft::getLevelSource()
{
	return storageSource;
}

int Minecraft::getLicenseId() {
	if (!LicenseCodes::isReady(_licenseId))
		_licenseId = platform()->checkLicense();
	return _licenseId;
}

void Minecraft::audioEngineOn() {
#ifndef STANDALONE_SERVER
    soundEngine->enable(true);
#endif
}
void Minecraft::audioEngineOff() {
#ifndef STANDALONE_SERVER
    soundEngine->enable(false);
#endif
}

void Minecraft::setIsCreativeMode(bool isCreative)
{
#ifdef CREATORMODE
	delete gameMode;
	gameMode = new CreatorMode(this);
	_isCreativeMode = true;
#else
    bool javaController=false;
#ifndef STANDALONE_SERVER
    javaController=dynamic_cast<JavaGameMode*>(gameMode)!=NULL;
#endif
    // A Java Survival controller is not the native Survival controller.
    // The boolean mode alone cannot identify which transport owns actions.
	if (!gameMode || isCreative != _isCreativeMode || javaController)
	{
		delete gameMode;
		if (isCreative) gameMode = new CreativeMode(this);
		else			gameMode = new SurvivalMode(this);
		_isCreativeMode = isCreative;
	}
#endif
	if (player)
		gameMode->initAbilities(player->abilities);
}

bool Minecraft::isCreativeMode() {
	return _isCreativeMode;
}

void Minecraft::toggleGameMode(bool persistToLevel)
{
	// A remote server owns the game mode; local world controls must not override it.
	if (level && level->isClientSide) return;
	const bool makeCreative = !isCreativeMode();

	// Keep this hot-path intentionally tiny. The old implementation did a
	// level.dat save from the UI click while the local RakNet host/client and GL
	// renderer were live; the crash log shows Scudo heap corruption surfacing in
	// RakPeer::RunUpdateCycle immediately after switching modes. Do not touch the
	// network save/packet path here. Persisted mode is saved by the normal level
	// save path when leaving/pausing.
	setIsCreativeMode(makeCreative);

	if (level && level->getLevelData()) {
		level->getLevelData()->setGameType(makeCreative ? GameType::Creative : GameType::Survival);
		level->getLevelData()->setSpawnMobs(true);
	}

	if (player && player->inventory) {
		// The player inventory object is kept alive across the in-game toggle.
		// Keep its container-mode flag in sync too, or Survival chest pulls still
		// behave like Creative until save/quit/rejoin constructs a new inventory.
		player->inventory->setCreativeMode(makeCreative);
		if (makeCreative) {
			player->inventory->clearInventoryWithDefault();
		} else {
			// Do not carry the Creative drawer into Survival.  Players can still
			// intentionally stock a chest in Creative first, then switch to Survival
			// and retrieve those chest contents normally.
			player->inventory->clearInventoryEmpty();
		}
	}
}

bool Minecraft::isKindleFire(int kindleVersion) {
	if (kindleVersion != 1)
		return false;

	std::string model = platform()->getPlatformStringVar(PlatformStringVars::DEVICE_BUILD_MODEL);
	std::string modelLower(model);
	std::transform(modelLower.begin(), modelLower.end(), modelLower.begin(), tolower);

	return (modelLower.find("kindle") != std::string::npos) && (modelLower.find("fire") != std::string::npos);
}

bool Minecraft::transformResolution(int* w, int* h)
{
	bool changed = false;

	// Kindle Fire 1: reporting wrong height in
	// certain cases (e.g. after screen lock)
	if (isKindleFire(1) && *h >= 560 && *h <= 620) {
		*h = 580;
		changed = true;
	}

	return changed;
}

ICreator* Minecraft::getCreator()
{
#ifdef CREATORMODE
	return ((CreatorMode*)gameMode)->getCreator();
#else
	return NULL;
#endif
}

void Minecraft::optionUpdated( const Options::Option* option, bool value ) {
	if (option == &Options::Option::FIRE_SPREAD) FireSpread::set(value);
	if(netCallback != NULL && option == &Options::Option::SERVER_VISIBLE) {
		ServerSideNetworkHandler* ss = (ServerSideNetworkHandler*) netCallback;
		ss->allowIncomingConnections(value);
	}
#ifndef STANDALONE_SERVER
	if (option == &Options::Option::CLASSIC_CONTROLS || option == &Options::Option::USE_TOUCHSCREEN || option == &Options::Option::USE_TOUCH_JOYPAD) {
		_reloadInput();
		setSize(width, height);
	}
	if ((option == &Options::Option::GRAPHICS || option == &Options::Option::AMBIENT_OCCLUSION) && levelRenderer != NULL) {
		levelRenderer->allChanged();
	}
#endif
}

void Minecraft::optionUpdated( const Options::Option* option, float value ) {
	if(option == &Options::Option::DEBUG_TICK_SPEED) {
		if (value < 1.0f) value = 1.0f;
		if (value > 20.0f) value = 20.0f;
		timer.timeScale = value;
	}
	if(option == &Options::Option::AMBIENT_LIGHT) {
		AmbientLight::set(value);
#ifndef STANDALONE_SERVER
		if (levelRenderer != NULL) levelRenderer->allChanged();
#endif
	}
#ifndef STANDALONE_SERVER
	if(option == &Options::Option::PIXELS_PER_MILLIMETER) {
		float basePixelsPerMillimeter = platform()->getPixelsPerMillimeter();
		float pixelsPerMillimeter = basePixelsPerMillimeter * (0.25f + (value / 100.0f) * 1.75f);
		pixelCalcUi.setPixelsPerMillimeter(pixelsPerMillimeter * Gui::InvGuiScale);
		pixelCalc.setPixelsPerMillimeter(pixelsPerMillimeter);
		setSize(width, height);
	}
#endif
}

void Minecraft::optionUpdated( const Options::Option* option, int value ) {
    if(option == &Options::Option::GUI_SCALE) {
        // reapply screen scaling using current window size
        setSize(width, height);
    }
}

#ifndef STANDALONE_SERVER
bool Minecraft::joinJavaServer(const std::string& address,const std::string& identity,bool online){
    if(level)return false;
    stopJavaServer();javaSession=new JavaGameSession();if(font)font->setJavaTextEnabled(true);
    if(!javaSession->connect(address,identity,online)){stopJavaServer();return false;}
    return true;
}
void Minecraft::stopJavaServer(){if(soundEngine)soundEngine->playServerSound("@reset",0,0,0,0,1,0);javaPackFontRuntime().clear(font,textures);if(javaSession&&textures)for(const auto& skin:javaSession->skinTextures)textures->removeTexture(skin.second);if(font)font->setJavaTextEnabled(false);delete javaSession;javaSession=NULL;appliedJavaInventoryRevision=0;appliedJavaWorldRevision=0;}

void Minecraft::updateJavaServer(){
#ifndef STANDALONE_SERVER
 if(!javaSession)return;
 javaSession->tick();
 // The user approved Zeus Practice's known pack. Scope requests to the
 // verified content hash; unrelated servers never inherit this approval.
 static uint64_t requestedPackConnection=0,requestedPackGeneration=0;
 if(requestedPackConnection!=javaSession->resourcePackConnection||requestedPackGeneration!=javaSession->resourcePackGeneration){
  if(soundEngine)soundEngine->playServerSound("@reset",0,0,0,0,1,0);
  requestedPackConnection=javaSession->resourcePackConnection;requestedPackGeneration=javaSession->resourcePackGeneration;
  for(size_t i=0;i<javaSession->resourcePacks.size();++i){const auto& pack=javaSession->resourcePacks[i];
   if(pack.id=="defacbe1-1109-38e9-9e51-279019aee4c8"&&pack.hash=="1edecb2bed1f44a6af0f488da6cff83bbcd59853")javaSession->requestPackFonts(i);
  }
 }
 javaPackFontRuntime().tick(*javaSession,font,textures);
 for(const auto& skin:javaSession->pendingSkins){
  const std::string key="java-skin/"+skin.url.substr(skin.url.find_last_of('/')+1);
  if(!textures->hasTexture(key)){
   textures->removeTexture(key); // Remove a failed lookup left by a context reset.
   // Preserve source dimensions: modern Java geometry uses all64 rows,
   // while legacy32-row skins retain the original humanoid renderer.
   TextureData image;image.w=64;image.h=skin.height;image.numBytes=64*skin.height*4;image.transparent=true;
   image.data=new unsigned char[image.numBytes];std::copy(skin.rgba.begin(),skin.rgba.begin()+image.numBytes,image.data);textures->assignTexture(key,image);if(std::getenv("TCPE_JAVA_TRACE_ENTITIES"))fprintf(stderr,"Java skin uploaded: %dx%d source texture\n",skin.width,skin.height);
  }
  javaSession->skinTextures[skin.url]=key;javaSession->skinHeights[skin.url]=skin.height;
 }
 if(!javaSession->pendingSkins.empty())javaSession->refreshItemSkins();
 javaSession->pendingSkins.clear();
 for(size_t i=0;i<javaSession->messages.size();++i)gui.addMessage(javaSession->messages[i],i<javaSession->messageSignatures.size()?javaSession->messageSignatures[i]:std::string());
 javaSession->messages.clear();javaSession->messageSignatures.clear();
 for(const auto& signature:javaSession->pendingChatDeletes)gui.deleteMessageBySignature(signature);javaSession->pendingChatDeletes.clear();
 if(!javaSession->error.empty()){if(!javaSession->errorShown||!dynamic_cast<DisconnectionScreen*>(screen)){javaSession->errorShown=true;setScreen(new DisconnectionScreen(javaSession->error));}return;}
 if(level&&level->isJavaServerLevel()&&appliedJavaWorldRevision!=javaSession->worldRevision){
  if(isGeneratingLevel||!_hasSignaledGeneratingLevelFinished)return;
  cameraTargetPlayer=NULL;levelRenderer->setLevel(NULL);particleEngine->setLevel(NULL);
  delete level->getLevelStorage();delete level;level=NULL;player=NULL;
  appliedJavaInventoryRevision=0;setScreen(new JavaConnectScreen());
 }
 const bool showingJavaDialog=showPendingJavaDialog(this)||showPendingJavaChatActions(this);
 if(!level&&javaSession->spawned&&javaSession->hasPosition){
  const auto& p=javaSession->position;
  if(javaSession->chunks.chunk(static_cast<int>(std::floor(p[0]/16.)),static_cast<int>(std::floor(p[2]/16.)))){
   appliedJavaWorldRevision=javaSession->worldRevision;
   setIsCreativeMode(false);delete gameMode;gameMode=new JavaGameMode(this);
   JavaLevel* serverLevel=new JavaLevel(new MemoryLevelStorage(),javaSession->chunks);
   JavaLocalPlayer* local=new JavaLocalPlayer(this,serverLevel,user,serverLevel->dimension->id);
   local->entityId=javaSession->playerId;local->moveTo(static_cast<float>(p[0]),static_cast<float>(p[1])-local->heightOffset,static_cast<float>(p[2]),0,0);
   setLevel(serverLevel,"Java server",local);local->moveTo(static_cast<float>(p[0]),static_cast<float>(p[1])-local->heightOffset,static_cast<float>(p[2]),0,0);serverLevel->addEntity(local);if(!showingJavaDialog)setScreen(NULL);
  }
 }
 if(level&&level->isJavaServerLevel()){
  if(soundEngine){for(const auto& sound:javaSession->pendingSounds)soundEngine->playServerSound((sound.volume<0?"@stop|":"@play|")+std::to_string(sound.source)+"|"+sound.name,float(sound.position[0]),float(sound.position[1]),float(sound.position[2]),float(sound.volume),float(sound.pitch),sound.seed,float(sound.fixedRange));javaSession->pendingSounds.clear();}
  if(particleEngine&&textures&&!isGeneratingLevel){
   static Random javaEffectRandom;unsigned effectBudget=256;for(const auto& effect:javaSession->pendingVisualEffects)for(unsigned i=0;i<effect.count&&effectBudget>0;++i,--effectBudget){auto p=effect.position;for(size_t axis=0;axis<3;++axis)if(effect.offset[axis]!=0)p[axis]+=javaEffectRandom.nextGaussian()*effect.offset[axis];
    if(effect.kind=="gust"||effect.kind=="small_gust")particleEngine->add(new JavaGustParticle(textures,level,float(p[0]),float(p[1]),float(p[2]),effect.kind=="small_gust"?.15f:1.f));
    else if(effect.kind=="gust_emitter_large"||effect.kind=="gust_emitter_small")particleEngine->add(new JavaGustEmitter(particleEngine,textures,level,float(p[0]),float(p[1]),float(p[2]),effect.kind=="gust_emitter_large"));
    else if(effect.kind=="firework_spark"){if(auto* spark=JavaFireworkParticles::rocketTrail(particleEngine,textures,level,effect))particleEngine->add(spark);}
    else if(effect.kind=="firework_explosion"&&JavaFireworkParticles::canSpawn())particleEngine->add(new JavaFireworkParticles::Starter(particleEngine,textures,level,effect));
   }
   javaSession->pendingVisualEffects.clear();
  }
  if(player&&!javaSession->lookCorrections.empty()){
   double yaw=player->yRot,pitch=player->xRot;for(const auto& correction:javaSession->lookCorrections)correction.apply(yaw,pitch);
   player->yRot=player->yRotO=player->yBodyRot=player->yBodyRotO=static_cast<float>(yaw);player->xRot=player->xRotO=static_cast<float>(pitch);javaSession->lookCorrections.clear();
   if(std::getenv("TCPE_JAVA_TRACE_ENTITIES"))fprintf(stderr,"Java server look applied: yaw=%.2f pitch=%.2f\n",yaw,pitch);
  }
  JavaLevel* serverLevel=static_cast<JavaLevel*>(level);
  if(serverLevel->serverChunks().version()!=javaSession->chunks.version()){
   const int previousMinY=serverLevel->minBuildHeight(),previousMaxY=serverLevel->maxBuildHeight();
   const auto previous=serverLevel->serverChunks();serverLevel->synchronize(javaSession->chunks);
   if(_hasSignaledGeneratingLevelFinished && !isGeneratingLevel){
   if(previousMinY!=serverLevel->minBuildHeight()||previousMaxY!=serverLevel->maxBuildHeight())levelRenderer->allChanged();
   for(const auto& entry:javaSession->chunks.entries()){
    if(previous.chunk(entry.first.first,entry.first.second)==entry.second.get())continue;
    levelRenderer->setDirty(entry.first.first*16-1,serverLevel->minBuildHeight(),entry.first.second*16-1,entry.first.first*16+16,serverLevel->maxBuildHeight()-1,entry.first.second*16+16);
   }
   for(const auto& entry:previous.entries())if(!javaSession->chunks.chunk(entry.first.first,entry.first.second))levelRenderer->setDirty(entry.first.first*16-1,serverLevel->minBuildHeight(),entry.first.second*16-1,entry.first.first*16+16,serverLevel->maxBuildHeight()-1,entry.first.second*16+16);
  }
  }
  if(_hasSignaledGeneratingLevelFinished&&!isGeneratingLevel&&appliedJavaInventoryRevision!=javaSession->inventoryRevision){
   applyJavaHotbar(this);appliedJavaInventoryRevision=javaSession->inventoryRevision;showJavaInventory(this,false);
  }
  if(_hasSignaledGeneratingLevelFinished&&!isGeneratingLevel)synchronizeJavaEntities(level,*javaSession);
  const auto day=javaSession->dayTime%24000;level->setTime(static_cast<long>(day*19200/24000));
  if(player){player->health=javaNativeHealth(javaSession->health);
   if(player->health>0&&dynamic_cast<DeathScreen*>(screen)){player->deathTime=0;setScreen(NULL);}
  }
 }
#endif
}

#else
bool Minecraft::joinJavaServer(const std::string&,const std::string&,bool){return false;}
void Minecraft::stopJavaServer(){}
void Minecraft::updateJavaServer(){}
#endif
