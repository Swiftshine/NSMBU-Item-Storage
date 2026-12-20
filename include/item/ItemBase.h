#pragma once

#include <actor/ActorState.h>

class Yoshi;

class ItemBase : public ActorMultiState
{
    SEAD_RTTI_OVERRIDE(ItemBase, ActorMultiState)
public:
    enum ItemCollectStatus
    {
        cCollectStatus_None   = 0,
        cCollectStatus_New    = 1,
        cCollectStatus_Repeat = 2,
    };

public:
    Yoshi* getEatenByYoshi() const;

    // Address: 0x02519580
    void afterCollect(ItemCollectStatus collect_status, s32 player_no);

protected:
    u32 _17c8[(0x1A90 - 0x17C8) / sizeof(u32)];
};
static_assert(sizeof(ItemBase) == 0x1A90);
