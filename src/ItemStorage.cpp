// TODO:
// - Do not store powerups via previous player state if it's being overwritten by a higher tier powerup
// - ...Actually use the B button
// - Save the stored item to what it was previously if the player exits the stage via the menu
// - Don't let mushrooms overwrite higher-tier items
// - Save/load

#include <telkin/Telkin.h>

#include <item/ItemBase.h>
#include <item/ItemMgr.h>
#include <input/PadCommon.h>
#include <input/InputMgr.h>
#include <player/PlayerMgr.h>
#include <player/PlayerObject.h>
#include <sound/SndAudioMgr.h>

#include <controller/seadControllerBase.h>

namespace istorage {

static u32 sStoredItemIndices[] = { -1u, -1u, -1u, -1u };

bool wasUpgrade(PlayerMode from, PlayerMode to) {
    if (from == cPlayerMode_Small || from == cPlayerMode_Normal) {
        return  (from == cPlayerMode_Small && to == cPlayerMode_Normal) ||
                to == cPlayerMode_Fire ||
                to == cPlayerMode_Ice ||
                to == cPlayerMode_Propeller ||
                to == cPlayerMode_Penguin ||
                to == cPlayerMode_Squirrel ||
                to == cPlayerMode_PSquirrel;
    }

    return false;
}

void storeItem(ItemBase* i, ItemBase::ItemCollectStatus collect_status, s32 player_no) {
    struct MyPlayer : public PlayerObject {
        PlayerMode getPreviousPlayerMode() const {
            return mModePrev;
        }

        PlayerMode getNextPlayerMode() const {
            return mModeNext;
        }
    };

    struct MyItem : public ItemBase {
        u32 getItemType() const {
            return *reinterpret_cast<const u32*>(reinterpret_cast<const u8*>(this) + 0x1808);
        }
    };

    MyPlayer* player = static_cast<MyPlayer*>(PlayerMgr::instance()->getPlayerObject(player_no));
    MyItem* item = static_cast<MyItem*>(i);
    item->afterCollect(collect_status, player_no);

    if (player == nullptr) {
        return;
    }

    // todo: proper powerup discrimination

    u32& index = sStoredItemIndices[player_no];

    switch (collect_status) {
        case ItemBase::cCollectStatus_None: return;
        case ItemBase::cCollectStatus_New: {
            // store the replaced item

            PlayerMode previous = player->getPreviousPlayerMode();
            PlayerMode current = player->getNextPlayerMode();

            if (wasUpgrade(previous, current)) {
                return;
            }

            const s32 playerModeToItemIndex[] = {
                -1, // Small (Invalid)
                0,  // Normal (Mushroom)
                4,  // Fire (Fire Flower)
                1,  // Mini (Mini Mushroom) (NSMBDS does not store this to my knowledge, which is stupid. so we're storing it here)
                7,  // Propeller (Propeller Mushroom)
                6,  // Penguin (Penguin Suit)
                5,  // Ice (Ice Flower)
                10,  // Squirrel (Super Acorn)
            };

            index = playerModeToItemIndex[player->getPlayerMode()];
            break;
        }

        case ItemBase::cCollectStatus_Repeat: {
            // store the repeat
            // "the item is a [whatever is specified in the comment], which corresponds to [index value]"

            s32 itemTypeToItemIndex[] = {
                0,     // Mushroom
                4,     // Fire Flower
                -1,    // Star (Invalid)
                5,     // Ice Flower
                -1,    // 1-Up (Invalid)
                7,     // Propeller Mushroom
                1,     // Mini Mushroom
                6,     // Penguin Suit
                10,    // Super Acorn
            };

            index = itemTypeToItemIndex[item->getItemType()];

            // don't store mushroom if a higher-tier powerup was received
            if (player->getPreviousPlayerMode() == PlayerMode::cPlayerMode_Normal && index == 0) {
                index = -1;
            }

            break;
        }
    }
}


// must be implemented on a powerup-by-powerup basis
// Fire Flower
tBranch(0x02516004, istorage::storeItem, tk::BranchType::bl);
// Ice Flower
tBranch(0x02516bc4, istorage::storeItem, tk::BranchType::bl);
// Mushroom
tBranch(0x025205c4, istorage::storeItem, tk::BranchType::bl);
// Mini Mushroom
tBranch(0x02521394, istorage::storeItem, tk::BranchType::bl);
// Super Acorn
tBranch(0x025220f4, istorage::storeItem, tk::BranchType::bl);
// Penguin Suit
tBranch(0x02523cdc, istorage::storeItem, tk::BranchType::bl);
// Propeller Mushroom
tBranch(0x02524a3c, istorage::storeItem, tk::BranchType::bl);

void checkItemSpawn(PlayerObject* player) {
    // overridden function
    player->setZPosition();

    s8 playerID = player->getPlayerNo();

    if (playerID == -1) {
        return;
    }

    // check player input for the "B" button on the Wiimote
    // (or whatever the equivalent is on other controllers)

    u32& itemIndex = sStoredItemIndices[player->getPlayerNo()];

    sead::ControllerBase* controllers = reinterpret_cast<sead::ControllerBase*>(reinterpret_cast<u8*>(InputMgr::instance()) + 0x10);
    sead::ControllerBase& controller = controllers[playerID];

    if (itemIndex != -1u && controller.isTrig(PadFlagCommon::cPadFlagCommon_Up)) {
        SndAudioMgr::instance()->startSystemSe("SE_SYS_STOCK_ITEM_USE");
        ItemMgr::instance()->spawnItemReward(player->getPos(), itemIndex, player->getPlayerNo());
        itemIndex = -1u;
    }
}

tBranch(0x028f30f4, istorage::checkItemSpawn, tk::BranchType::bl);

}
