#ifndef NET_MINECRAFT_CLIENT_PLAYER__LocalPlayer_H__
#define NET_MINECRAFT_CLIENT_PLAYER__LocalPlayer_H__

//package net.minecraft.client.player;

#include "input/IMoveInput.h"
#include "NativeInventoryClientState.h"
#include "../User.h"
#include "../../platform/input/Keyboard.h"
#include "../../util/SmoothFloat.h"
#include "../../world/entity/player/Player.h"

class Minecraft;
class BrewingStandTileEntity;
class Stat;
class CompoundTag;

class LocalPlayer: public Player
{
	typedef Player super;
public:
 bool isSprinting()const{return sprinting;}
	LocalPlayer(Minecraft* minecraft, Level* level, User* user, int dimension, bool isCreative);
	~LocalPlayer();

	void _init();
	virtual void reset();

	void tick();
    void nativeInventoryRestored();
    bool nativeInventoryReady = false;
    std::string nativeInventoryState;
    NativeInventoryClientState nativeTransactions;
    bool nativeTransactionsEnabled() const;
    bool nativeApplySnapshot(const std::vector<ItemInstance>& items, const NativeHotbarState& hotbar, const NativeInventorySnapshot& state);
    bool nativeSubmitAction(NativeInventoryAction action, const NativeHotbarState* hotbar = NULL);
    void nativeFlushHotbar();
    void nativeStopUsingItem();
    void completeUsingItem() override;
    void nativeApplyPrediction();
    int nativeBackingSlot(const ItemInstance* item) const;
    bool nativeDropSlot(int slot, int count = -1, bool randomly = false);
    bool nativeTransfer(int containerId, bool fromContainer, int slot, int destination, int count);
    int nativeCraftX=0,nativeCraftY=0,nativeCraftZ=0;

    void move(float xa, float ya, float za);

    void aiStep();
    void updateAi();

	void setKey(int eventKey, bool eventKeyState);
    void releaseAllKeys();

    void addAdditonalSaveData(CompoundTag* entityTag);
    void readAdditionalSaveData(CompoundTag* entityTag);

    void closeContainer();

	void drop(ItemInstance* item, bool randomly);
    void take(Entity* e, int orgCount);

	void startCrafting(int x, int y, int z, int tableSize);
	void startStonecutting(int x, int y, int z);

	void openContainer(ChestTileEntity* container);
	void openFurnace(FurnaceTileEntity* e);
	void openBrewingStand(BrewingStandTileEntity* e) override;

    bool isSneaking();

    void actuallyHurt(int dmg);
    void hurtTo(int newHealth);
	void die(Entity* source);

    void respawn();

    void animateRespawn() {}
	float getFieldOfViewModifier();
	void chat(const std::string& message) {}
    void displayClientMessage(const std::string& messageId);

    void awardStat(Stat* stat, int count) {
        //minecraft->stats.award(stat, count);
        //minecraft->achievementPopup.popup("Achievement get!", stat.name);
    }
	void causeFallDamage( float distance );

	virtual int startSleepInBed(int x, int y, int z);
	virtual void stopSleepInBed(bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint);

	void swing();
	virtual void openTextEdit( TileEntity* tileEntity );
	virtual float getWalkingSpeedModifier();
private:
	void calculateFlight(float xa, float ya, float za);
	bool isSolidTile(int x, int y, int z);
	void updateArmorTypeHash();
public:
	IMoveInput* input;
	bool autoJumpEnabled;
protected:
	Minecraft* minecraft;
	int jumpTriggerTime;
	int ascendTriggerTime;
	int descendTriggerTime;
	bool ascending, descending;
private:
    // local player fly
    // -----------------------
    float flyX, flyY, flyZ;

    // smooth camera settings
    SmoothFloat smoothFlyX;
    SmoothFloat smoothFlyY;
    SmoothFloat smoothFlyZ;

	int autoJumpTime;

	int sentInventoryItemId;
	int sentInventoryItemData;

	int armorTypeHash;

	// sprinting
	bool sprinting;
	int  sprintDoubleTapTimer;
	bool prevForwardHeld;
    int nativeUseCompletionWaitTicks=0;
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER__LocalPlayer_H__*/
