#pragma once

#include <common.h>
#include <spm/dispdrv.h>
#include <wii/mtx.h>

// TODO: probably called statuswindow

CPP_WRAPPER(spm::hud)

USING(wii::mtx::Vec2)

typedef void (CountdownDoneCb)();

typedef struct HudFlipTimeCell {
    int state;
    bool deplete;
    u8 pad_0x5[3];
    int depleteProgress;
    float pos;
    float destPos;
    int pauseRelated;
} HudFlipTimeCell;
SIZE_ASSERT(HudFlipTimeCell, 0x18)

typedef struct
{
/* 0x000 */ s32 flags;
/* 0x004 */ s32 unknown_0x004;
/* 0x008 */ f32 hudMoveProgress;
/* 0x00C */ f32 hudMoveProgressTarget;
/* 0x010 */ f32 hudMoveScl;
/* 0x014 */ f32 lastHudMoveScl;
/* 0x018 */ f32 hudMoveDestScl;
/* 0x01C */ f32 hudMoveSpeed;
/* 0x020 */ Vec2 basePos;
/* 0x028 */ f32 unknown_0x028;
/* 0x02C */ f32 unknown_0x02c;
/* 0x030 */ Vec2 onScreenPos;
/* 0x038 */ f32 unknown_0x038;
/* 0x03C */ f32 unknown_0x03c;
/* 0x040 */ Vec2 offScreenPos;
/* 0x048 */ u8 unknown_0x048[0x050 - 0x048];
/* 0x050 */ s32 hp;
/* 0x054 */ s32 maxHp;
/* 0x058 */ s32 coins;
/* 0x05C */ s32 xp;
/* 0x060 */ s32 arcadeTokens;
/* 0x064 */ s32 hpChgBlinkTime;
/* 0x068 */ s32 coinChgBlinkTime;
/* 0x06C */ s32 dangerSfxId;
/* 0x070 */ s16 dangerSfxCtr;
/* 0x072 */ s16 inPeril;
/* 0x074 */ f32 tabDestAlphaScl;
/* 0x078 */ f32 tabAlphaScl;
/* 0x07C */ s32 idleTimer;
/* 0x080 */ f32 flipMeterBoxScl;
/* 0x084 */ HudFlipTimeCell flipTimeCells[10];
/* 0x174 */ bool flipMeterForceDisp;
/* 0x175 */ u8 pad_0x175[3];
/* 0x178 */ s32 countdownTimer;
/* 0x17C */ CountdownDoneCb *countdownCallback;
/* 0x180 */ s64 countdownDecrementTime;
/* 0x188 */ f32 arcadeTokenYOffset;
/* 0x18C */ s32 coinRegisterSfxId;
} HudWork;
SIZE_ASSERT(HudWork, 0x190)

DECOMP_STATIC(HudWork * hud_wp)

void hudInit();
void hudReInit();
void hudLoadStats();
void hudMain();
void hudGetPos(f32 * x, f32 * y);
void hudUnhideAlt();
void hudHide();
void func_80199b0c();
void func_80199b5c();
 void hudUnhide();
void hudUnblockDisp();
void hudBlockDisp();
void func_80199c9c();
void func_80199cb0();
void hudStartCountdown(u32 length, CountdownDoneCb * cb);
bool hudCheckStatsDesynced();
void hudUpdateStats();
DispCallback hudDisp;
void hudRestoreFlipTimeCells();
void hudDepleteFlipTimeCell(s32 idx);
void func_8019b0dc();
void func_8019be84();
void func_8019bea8(f32 p1);

CPP_WRAPPER_END()
