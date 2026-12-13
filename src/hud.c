#include <common.h>
#include <spm/camdrv.h>
#include <spm/debug.h>
#include <spm/dispdrv.h>
#include <spm/spmario.h>
#include <spm/spmario_snd.h>
#include <spm/hud.h>
#include <spm/mario.h>
#include <spm/mario_pouch.h>
#include <spm/windowdrv.h>
#include <spm/winmgr.h>
#include <spm/seqdrv.h>
#include <wii/base.h>
#include <wii/os.h>
#include <msl/stdarg.h>
#include <msl/stdio.h>
#include <msl/string.h>
#include <msl/math.h>

extern "C" {
    u32 __OsBusClock : 0x800000f8;
    extern HudWork* lbl_805ae100;
    #define hudWp lbl_805ae100
    void hudInit(void) {
        memset(lbl_805ae100, 0, 0x190);
        
        lbl_805ae100->hudMoveSpeed = 0.0f;
        lbl_805ae100->onScreenPos.x = 1.0f;
        lbl_805ae100->onScreenPos.y = 1.0f;
        lbl_805ae100->offScreenPos.x = 1.0f;
        lbl_805ae100->offScreenPos.y = 2.0f;

        hudBlockDisp();
        
        lbl_805ae100->tabAlphaScl = 1.0f;
        lbl_805ae100->tabDestAlphaScl = 1.0f;
        lbl_805ae100->flipMeterForceDisp = false;
        lbl_805ae100->flipMeterBoxScl = 1.0f;
        memset((lbl_805ae100->flipTimeCells), 0, sizeof(lbl_805ae100->flipTimeCells));
        lbl_805ae100->hpChgBlinkTime = 0;
        lbl_805ae100->coinChgBlinkTime = 0;
        
        func_8019be84();
        func_8019bea8(1.0f);
        
        lbl_805ae100->coinRegisterSfxId = -1;
    }
    // NON_MATCHING hudReInit
    // regswap between r30 and r31
    void hudReInit(void) {  
        hudBlockDisp();
        
        hudUnhide();
        
        lbl_805ae100->flags &= 0xFFFCFFFF;
        lbl_805ae100->unknown_0x004 =0;
        
        hudLoadStats();
        
        lbl_805ae100->flipMeterForceDisp = false;
        lbl_805ae100->flipMeterBoxScl = 0.0f;
        memset((lbl_805ae100->flipTimeCells), 0, sizeof(lbl_805ae100->flipTimeCells));
        lbl_805ae100->hpChgBlinkTime = 0;
        lbl_805ae100->coinChgBlinkTime = 0;
        func_8019bea8(0);
        lbl_805ae100->coinRegisterSfxId = -1;
        lbl_805ae100->flags &= 0xFFFBFFFF;
    }

    // used in this function as an inline
    void hudLoadStats() {
        HudWork * temp = lbl_805ae100;
        
        temp->hp = pouchGetHp();
        temp->maxHp = pouchGetMaxHp();
        temp->xp = pouchGetXp();
        temp->coins = pouchGetCoin();
        temp->arcadeTokens = pouchGetArcadeTokens();
    }

    void hudMain(void) {
        f32 temp_f2;
        f32 temp_f3;
        f32 var_f0;
        s32 temp_r3;
        s32 var_r3_2;
        MarioWork* temp_r31;

        temp_r31 = marioGetPtr();
        temp_r3 = seqGetSeq();

        switch (temp_r3) {
            case 3:
            case 2:
                if (func_80058c80() || (!marioChkKey() && windowCheckOpen()) || temp_r31->motionId == 0x44|| temp_r31->motionId == 0x23 || ((u16) (temp_r31->motionId + 0xFFE1) <= 2U)) {
                    if (hudWp->flags & 0x1100) {
                        hudWp->flags |= 0xa00;
                        hudWp->flags &= ~0x500;
                    }
                }
                else {
                    if (!(hudWp->flags & 0x1100)) {
                        hudWp->flags &= ~0xA00;
                        hudWp->flags |= 0x500;
                    }
                }
                if (hudWp->flags & 0x1000) {
                    hudWp->flags &=  ~0xA00;
                }
                if (hudWp->flags & 0x2000) {
                    hudWp->flags &= ~0x500;
                }
                break;
            default:
                if (hudWp->flags & 0x1100) {
                    hudWp->flags |= 0xA00;
                    hudWp->flags &= ~0x500;
                } 
        }
        
        if (hudWp->flags & 0x400 || hudWp->flags & 0x800 || hudWp->flags & 0x4000 || hudWp->flags & 0x8000) {
            hudWp->lastHudMoveScl = hudWp->hudMoveScl;
            if (hudWp->flags & 0x4400) {
                var_f0 = 1.0f;
            } else {
                var_f0 = 0.0f;
            }
            hudWp->hudMoveDestScl = var_f0;
            hudWp->hudMoveProgress = 0f;
            if (hudWp->flags & 0x4400) {
                if (camGetPtr(0xB)->flag & 0x10000000) {
                    var_r3_2 = 0x20;
                } 
                else {
                    var_r3_2 = 0x10;
                }
                var_f0 = var_r3_2 / hudWp->hudMoveSpeed;
            } else {
                var_f0 = 28.0f / hudWp->hudMoveSpeed;
            }
            hudWp->hudMoveProgressTarget = var_f0;
            hudWp->flags &= 0xFFFFFBFF;
            hudWp->flags &= 0xFFFFF7FF;
            hudWp->flags &= 0xFFFFBFFF;
            hudWp->flags &= 0xFFFF7FFF;
            if (hudWp->flags & 2) {
                hudWp->flags &= 0xFFFFFFFD;
                hudWp->hudMoveProgress = hudWp->hudMoveProgressTarget;
                hudWp->hudMoveScl = hudWp->hudMoveDestScl;
            }
        }
        if (camGetPtr(0xB)->flag & 0x2000) {
            hudWp->hudMoveProgress = hudWp->hudMoveProgressTarget;
            hudWp->hudMoveScl = hudWp->hudMoveDestScl;
        }
        
        hudWp->hudMoveProgress += (60.0f / gp->fps);

        if (hudWp->hudMoveProgress >= hudWp->hudMoveProgressTarget) {
            hudWp->hudMoveProgress = hudWp->hudMoveProgressTarget;
            hudWp->hudMoveScl = hudWp->hudMoveDestScl;
        } 
        else {
            hudWp->hudMoveScl = (hudWp->hudMoveDestScl - hudWp->lastHudMoveScl) * ( 1.0f - cosf(((hudWp->hudMoveProgress * 3.1415927f) / hudWp->hudMoveProgressTarget))) / 2 + hudWp->lastHudMoveScl;
        }

        // substituting the temp vars with their values doesn't work for the y calculation for some reason
        temp_f3 = hudWp->hudMoveScl;
        temp_f2 = 1f - hudWp->hudMoveScl;
        hudWp->basePos.x = (hudWp->onScreenPos.x * temp_f3) + (hudWp->offScreenPos.x * temp_f2);
        hudWp->basePos.y = (hudWp->onScreenPos.y * temp_f3) + (hudWp->offScreenPos.y * temp_f2);
        hudUpdateStats();
        
        if (!(hudWp->flags & 1)) {
            dispEntry(0xB, 4, 700.0f, &hudDisp, 0);
        }
        
        // this is, well... the 3d countdown stuff
        if (hudWp->flags & 0x40000) {
            if (!marioKeyOffChk())  {
                if (!marioCtrlOffChk()) {
                        if (seqGetSeq() == 2 && !spmarioGetSystemLevel()) {
                            hudWp->countdownDecrementTime += gp->unknown_0x108;
                            if (0x3e8 < (((hudWp->countdownDecrementTime) / ((__OsBusClock >> 2) / 1000)))) {
                                hudWp->countdownDecrementTime = 0;
                                hudWp->countdownTimer -= 1;
                                if (hudWp->countdownTimer == 0x1E) {
                                    spsndSFXOn("SFX_SYS_100DAN_COUNT30");
                                }
                                else if (hudWp->countdownTimer == 0x14) {
                                    spsndSFXOn("SFX_SYS_100DAN_COUNT20");
                                } 
                                else {
                                    if (hudWp->countdownTimer == 10) {
                                        spsndSFXOn("SFX_SYS_100DAN_COUNT20");
                                    } 
                                    else if (hudWp->countdownTimer == 10) {
                                        spsndSFXOn("SFX_SYS_100DAN_COUNT20");
                                    }
                                    else if ((hudWp->countdownTimer <= 9) && (hudWp->countdownTimer >= 6)) {
                                        spsndSFXOn("SFX_SYS_100DAN_COUNTDOWN1");
                                    }
                                    else if ((hudWp->countdownTimer <= 5) && (hudWp->countdownTimer >= 1)) {
                                        spsndSFXOn("SFX_SYS_100DAN_COUNTDOWN2");
                                    }
                                    else if (hudWp->countdownTimer == 0) {
                                        spsndSFXOn("SFX_SYS_100DAN_COUNTDOWN3");
                                    }
                                }
                                if (hudWp->countdownTimer < 0) {
                                    hudWp->countdownTimer = 0;
                                    if (hudWp->countdownCallback != NULL) {
                                        hudWp->countdownCallback();
                                    }
                                }
                            }
                        }
                    }
                }
            }
    }
    
    void hudGetPos(f32 * x, f32 * y) {
        *x = lbl_805ae100->basePos.x;
        *y = lbl_805ae100->basePos.y;
    }

    void hudUnhideAlt() {
        lbl_805ae100->flags &= ~0xa00;
        lbl_805ae100->flags &= ~0xA000;
        lbl_805ae100->flags |= 0x5000;
    }

    void hudHide() {
        lbl_805ae100->flags &= ~0x500;
        lbl_805ae100->flags &= ~0x5000;
        lbl_805ae100->flags |= 0xA000;
    }

    void func_80199b0c(void) {
        lbl_805ae100->flags &= ~0xA00;
        lbl_805ae100->flags &= 0xFFFF5FFF;
        lbl_805ae100->flags |= 0x5000;
        lbl_805ae100->flags |= 2;
    }

    void func_80199b5c(void) {
        lbl_805ae100->flags &= ~0x500;
        lbl_805ae100->flags &= ~0x5000;
        lbl_805ae100->flags |= 0xA000;
        lbl_805ae100->flags |= 2;
    }

    // TODO: make the compiler NOT deadstrip this
    inline void hudUnhide() {
        if (lbl_805ae100->flags & 0x1000) {
            lbl_805ae100->flags &= 0xFFFFEFFF;
            lbl_805ae100->flags &= ~0xA00;
            lbl_805ae100->flags |= 0x500;
        } else if (lbl_805ae100->flags & 0x100) {
            lbl_805ae100->flags &= ~0xA00;
            lbl_805ae100->flags |= 0x500;
        }
        if (lbl_805ae100->flags & 0x2000) {
            lbl_805ae100->flags &= 0xFFFFDFFF;
            lbl_805ae100->flags |= 0xA00;
            lbl_805ae100->flags &= ~0x500;
        } else if (lbl_805ae100->flags & 0x200) {
            lbl_805ae100->flags |= 0xA00;
            lbl_805ae100->flags &= ~0x500;
        }
    }

    void hudUnblockDisp(void) {
        lbl_805ae100->flags &= 0xFFFFFFFE;
    }

    // more inlines yay
    void hudBlockDisp() {
        lbl_805ae100->flags |= 1;
    }

    void func_80199c9c(void) {
        lbl_805ae100->flags |= 0x10000;
    }

    void func_80199cb0() {
        lbl_805ae100->flags &= 0xFFFEFFFF;
    }

    void hudStartCountdown(u32 length, CountdownDoneCb * cb) {
        lbl_805ae100->flags |= 0x40000;
        lbl_805ae100->countdownTimer = (s32)length;
        lbl_805ae100->countdownCallback = cb;
        lbl_805ae100->countdownDecrementTime = 0;
    }

    void func_8019be84() {
        lbl_805ae100->dangerSfxCtr = 0;
        lbl_805ae100->dangerSfxId = -1;
        lbl_805ae100->inPeril = 0;
    }

    void func_8019bea8(f32 y) {
        lbl_805ae100->arcadeTokenYOffset = y;
    }
}
