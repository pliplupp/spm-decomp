/*
    WARNING: Not fully decompiled
    This file IS linked into the final dol, but two functions here are fakematched with asm
    TODO: match fsort and qqsort
    (these functions have been added here as ASM temporarily. apparently NWPlayer had a pretty bad time trying to match their counterparts in TTYD - pliplupp)
*/

#include <common.h>
#include <spm/mapdrv.h>
#include <spm/spmario.h>
#include <spm/system.h>
#include <wii/gx.h>
#include <wii/mtx.h>
#include <wii/os.h>
#include <msl/math.h>
#include <msl/stdarg.h>
#include <msl/stdio.h>
#include <msl/string.h>

extern "C" {

#define SQUARE(x) ((x) * (x))
#define CUBE(x) ((x) * (x) * (x))
#define QUART(x) ((x) * (x) * (x) * (x))

// .bss
static OSMutex sysMutex;
static char * tmp0[0xc00];
static char tmp1[0x100];

// .sdata
static OSMutex * sysMutexP = &sysMutex;
static u32 randomSeed = 1;

// .sbss
static s32 (*comp)(void*, void*);
static u32 lo;
static u32 hi;
static u32 gt;
static u32 tail;
static u32 p;
static u32 token;

// .rodata
static f32 angleABTBL[] = {
    1.000000, 1.273187, 1.273030, 1.272768, 1.272402, 1.271932, 1.271358, 1.270681, 1.269902,
    1.269021, 1.268038, 1.266956, 1.265774, 1.264494, 1.263116, 1.261643, 1.260075, 1.258413,
    1.256659, 1.254815, 1.252881, 1.250859, 1.248752, 1.246560, 1.244285, 1.241929, 1.239494,
    1.236981, 1.234393, 1.231731, 1.228997, 1.226192, 1.223320, 1.220382, 1.217379, 1.214315,
    1.211189, 1.208006, 1.204766, 1.201471, 1.198124, 1.194727, 1.191281, 1.187787, 1.184250,
    1.180669, 1.177047, 1.173386, 1.169687, 1.165952, 1.162184, 1.158384, 1.154553, 1.150693,
    1.146806, 1.142893, 1.138957, 1.134998, 1.131018, 1.127019, 1.123002, 1.118969, 1.114920,
    1.110858, 1.106783, 1.102697, 1.098601, 1.094496, 1.090384, 1.086266, 1.082142, 1.078014,
    1.073883, 1.069750, 1.065616, 1.061482, 1.057348, 1.053216, 1.049087, 1.044960, 1.040838,
    1.036721, 1.032610, 1.028504, 1.024406, 1.020316, 1.016234, 1.012160, 1.008097, 1.004043,
    1.000000,
};

// string pool dummy function i guess
void ilovestringpools();
void dummy(const char *);
void ilovestringpools() {
    dummy(".");
    dummy("./map");
    dummy("./a");
    dummy("assertion \"%s\" failed.\n \"%s\"\n");
    dummy("system.c");
    
    // dummy() :
    dummy("nel < MAX_ELEMENT");
    
    // dummy(), japan :
    dummy("\x97\x76\x91\x66\x90\x94\x82\xAA\x91\xBD\x82\xB7\x82\xAC\x82\xC4\x83\x6F\x83\x62\x83\x74\x83\x40\x82\xAA\x91\xAB\x82\xE8\x82\xDC\x82\xB9\x82\xF1");

    dummy("size < MAX_ELEMENT_SIZE");
    dummy("\x82\x50\x97\x76\x91\x66\x82\xCC\x83\x54\x83\x43\x83\x59\x82\xAA\x91\xE5\x82\xAB\x82\xAD\x82\xC4\x83\x6F\x83\x62\x83\x74\x83\x40\x82\xAA\x91\xAB\x82\xE8\x82\xDC\x82\xB9\x82\xF1");
    dummy("[%8s:% 4d] %s");
    dummy("\0\0");
};

void sysInitMutex()
{
    OSInitMutex(sysMutexP);
}

const char * getSpmarioDVDRoot()
{
    return ".";
}

const char * getMapdataDvdRoot()
{
    return "./map";
}

s32 __assert(const char * filename, s32 line, const char * assertion)
{
    OSPanic(filename, line, assertion);

    return 1;
}

s32 __assert2(const char * filename, s32 line, const char * assertion, const char * message, ...)
{
    char buf[1024];
    va_list args;

    va_start(args, message);
    vsprintf(buf, message, args);
    va_end(args);

    OSPanic(filename, line, "assertion \"%s\" failed.\n \"%s\"\n", assertion, buf);

    return 1;
}

s32 roundi(f32 x)
{
    if (!(x >= 0.0f))
        return -(s32) (0.5 - x);
    else
        return (s32) (0.5 + x);
}

f32 reviseAngle(f32 angle)
{
    angle = fmodf(angle, 360.0);

    // NaN check
    if (angle != angle)
        angle = 0.0f;

    // Convert negative angles to positive
    if (angle < 0.0f)
    {
        angle += 360.0f;

        // Account for rounding errors?
        if (angle >= 360.0f)
            angle = 0.0f;
    }

    return angle;
}

f32 distABf(f32 x1, f32 z1, f32 x2, f32 z2)
{
    return sqrtf(SQUARE(x2 - x1) + SQUARE(z2 - z1));
}

f32 compAngle(f32 a, f32 b)
{
    if (fabsf(b - a) >= 180.0f)
    {
        if (b < a)
            b += 360.0f;
        else
            b -= 360.0f;
    }
    return b - a;
}

f32 angleABf(f32 x1, f32 z1, f32 x2, f32 z2)
{
    f32 xDiff;
    f32 zDiff;
    f32 absXDiff;
    f32 absZDiff;
    f32 tangent;
    f32 angle;

    xDiff = x2 - x1;
    zDiff = z2 - z1;
    absXDiff = fabsf(xDiff);
    absZDiff = fabsf(zDiff);
    if (absXDiff > absZDiff)
    {
        tangent = (absZDiff / absXDiff) * 45.0f;
        angle = tangent * angleABTBL[roundi(tangent * 2.0f)];
        if (xDiff >= 0.0f)
        {
            if (zDiff >= 0.0f)
                return angle + 90.0f;
            else
                return 90.0f - angle;
        }
        else
        {
            if (zDiff >= 0.0f)
                return 270.0f - angle;
            else
                return angle + 270.0f;
        }
    }
    else
    {
        if (absZDiff == 0.0f)
        {
            return 0.0f;
        }

        tangent = (absXDiff / absZDiff) * 45.0f;
        angle = tangent * angleABTBL[roundi(tangent * 2.0f)];
        if (zDiff >= 0.0f)
        {
            if (xDiff >= 0.0f)
                return 180.0f - angle;
            else
                return angle + 180.0f;
        }
        else
        {
            if (xDiff >= 0.0f)
                return angle;
            else
                return 360.0f - angle;
        }
    }
}

void sincosf(f32 x, f32 * sinx, f32 * cosx)
{
    *sinx = sinf((x * 3.141592741012573f) / 180.0f);
    *cosx = -cosf((x * 3.141592741012573f) / 180.0f);
}

void movePos(f32 distance, f32 angle, f32 * x, f32 * z)
{
    f32 c;
    f32 s;
    s = (f32) sin(DEG_TO_RAD(angle));
    c = (f32) cos(DEG_TO_RAD(angle));
    *x += distance * s;
    *z -= distance * c;
}

#ifdef __MWERKS__
asm void fsort(char ** table, size_t size) {
                                        nofralloc
/* 8019C9D4 00181554  94 21 FF D0 */	stwu r1, -0x30(r1)
/* 8019C9D8 00181558  7C 08 02 A6 */	mflr r0
/* 8019C9DC 0018155C  90 01 00 34 */	stw r0, 0x34(r1)
/* 8019C9E0 00181560  BE C1 00 08 */	stmw r22, 0x8(r1)
/* 8019C9E4 00181564  7C 76 1B 78 */	mr r22, r3
/* 8019C9E8 00181568  7C 97 23 78 */	mr r23, r4
/* 8019C9EC 0018156C  3B E0 00 01 */	li r31, 0x1
/* 8019C9F0 00181570  3B A0 00 20 */	li r29, 0x20
/* 8019C9F4 00181574  3B C0 00 00 */	li r30, 0x0
@L_8019C9F8:
/* 8019C9F8 00181578  38 17 FF FF */	subi r0, r23, 0x1
/* 8019C9FC 0018157C  28 17 00 02 */	cmplwi r23, 0x2
/* 8019CA00 00181580  54 00 10 3A */	slwi r0, r0, 2
/* 8019CA04 00181584  7F 76 02 14 */	add r27, r22, r0
/* 8019CA08 00181588  93 6D 8A 78 */	stw r27, tail(r0)
/* 8019CA0C 0018158C  40 82 00 3C */	bne @L_8019CA48
/* 8019CA10 00181590  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CA14 00181594  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CA18 00181598  80 9B 00 00 */	lwz r4, 0x0(r27)
/* 8019CA1C 0018159C  7D 89 03 A6 */	mtctr r12
/* 8019CA20 001815A0  4E 80 04 21 */	bctrl
/* 8019CA24 001815A4  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CA28 001815A8  40 81 05 48 */	ble @L_8019CF70
/* 8019CA2C 001815AC  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CA30 001815B0  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CA34 001815B4  80 04 00 00 */	lwz r0, 0x0(r4)
/* 8019CA38 001815B8  90 6D 8A 7C */	stw r3, p(r0)
/* 8019CA3C 001815BC  90 16 00 00 */	stw r0, 0x0(r22)
/* 8019CA40 001815C0  90 64 00 00 */	stw r3, 0x0(r4)
/* 8019CA44 001815C4  48 00 05 2C */	b @L_8019CF70
@L_8019CA48:
/* 8019CA48 001815C8  28 17 00 04 */	cmplwi r23, 0x4
/* 8019CA4C 001815CC  40 82 00 1C */	bne @L_8019CA68
/* 8019CA50 001815D0  38 7B FF FC */	subi r3, r27, 0x4
/* 8019CA54 001815D4  92 CD 8A 6C */	stw r22, lo(r0)
/* 8019CA58 001815D8  7F 7A DB 78 */	mr r26, r27
/* 8019CA5C 001815DC  93 6D 8A 74 */	stw r27, gt(r0)
/* 8019CA60 001815E0  90 6D 8A 70 */	stw r3, hi(r0)
/* 8019CA64 001815E4  48 00 03 C0 */	b @L_8019CE24
@L_8019CA68:
/* 8019CA68 001815E8  28 17 00 28 */	cmplwi r23, 0x28
/* 8019CA6C 001815EC  40 80 01 58 */	bge @L_8019CBC4
/* 8019CA70 001815F0  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CA74 001815F4  56 E0 08 3A */	extlwi r0, r23, 30, 1
/* 8019CA78 001815F8  7F 56 02 14 */	add r26, r22, r0
/* 8019CA7C 001815FC  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CA80 00181600  80 9B 00 00 */	lwz r4, 0x0(r27)
/* 8019CA84 00181604  7D 89 03 A6 */	mtctr r12
/* 8019CA88 00181608  4E 80 04 21 */	bctrl
/* 8019CA8C 0018160C  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CA90 00181610  40 81 00 A4 */	ble @L_8019CB34
/* 8019CA94 00181614  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CA98 00181618  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CA9C 0018161C  80 9A 00 00 */	lwz r4, 0x0(r26)
/* 8019CAA0 00181620  7D 89 03 A6 */	mtctr r12
/* 8019CAA4 00181624  4E 80 04 21 */	bctrl
/* 8019CAA8 00181628  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CAAC 0018162C  40 80 00 28 */	bge @L_8019CAD4
/* 8019CAB0 00181630  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CAB4 00181634  80 1A 00 00 */	lwz r0, 0x0(r26)
/* 8019CAB8 00181638  80 64 00 00 */	lwz r3, 0x0(r4)
/* 8019CABC 0018163C  90 04 00 00 */	stw r0, 0x0(r4)
/* 8019CAC0 00181640  80 16 00 00 */	lwz r0, 0x0(r22)
/* 8019CAC4 00181644  90 6D 8A 7C */	stw r3, p(r0)
/* 8019CAC8 00181648  90 1A 00 00 */	stw r0, 0x0(r26)
/* 8019CACC 0018164C  90 76 00 00 */	stw r3, 0x0(r22)
/* 8019CAD0 00181650  48 00 00 D0 */	b @L_8019CBA0
@L_8019CAD4:
/* 8019CAD4 00181654  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CAD8 00181658  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CADC 0018165C  80 7A 00 00 */	lwz r3, 0x0(r26)
/* 8019CAE0 00181660  80 84 00 00 */	lwz r4, 0x0(r4)
/* 8019CAE4 00181664  7D 89 03 A6 */	mtctr r12
/* 8019CAE8 00181668  4E 80 04 21 */	bctrl
/* 8019CAEC 0018166C  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CAF0 00181670  40 80 00 28 */	bge @L_8019CB18
/* 8019CAF4 00181674  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CAF8 00181678  80 1A 00 00 */	lwz r0, 0x0(r26)
/* 8019CAFC 0018167C  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CB00 00181680  90 16 00 00 */	stw r0, 0x0(r22)
/* 8019CB04 00181684  80 04 00 00 */	lwz r0, 0x0(r4)
/* 8019CB08 00181688  90 6D 8A 7C */	stw r3, p(r0)
/* 8019CB0C 0018168C  90 1A 00 00 */	stw r0, 0x0(r26)
/* 8019CB10 00181690  90 64 00 00 */	stw r3, 0x0(r4)
/* 8019CB14 00181694  48 00 00 8C */	b @L_8019CBA0
@L_8019CB18:
/* 8019CB18 00181698  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CB1C 0018169C  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CB20 001816A0  80 04 00 00 */	lwz r0, 0x0(r4)
/* 8019CB24 001816A4  90 6D 8A 7C */	stw r3, p(r0)
/* 8019CB28 001816A8  90 16 00 00 */	stw r0, 0x0(r22)
/* 8019CB2C 001816AC  90 64 00 00 */	stw r3, 0x0(r4)
/* 8019CB30 001816B0  48 00 00 70 */	b @L_8019CBA0
@L_8019CB34:
/* 8019CB34 001816B4  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CB38 001816B8  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CB3C 001816BC  80 9A 00 00 */	lwz r4, 0x0(r26)
/* 8019CB40 001816C0  7D 89 03 A6 */	mtctr r12
/* 8019CB44 001816C4  4E 80 04 21 */	bctrl
/* 8019CB48 001816C8  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CB4C 001816CC  40 81 00 1C */	ble @L_8019CB68
/* 8019CB50 001816D0  80 76 00 00 */	lwz r3, 0x0(r22)
/* 8019CB54 001816D4  80 1A 00 00 */	lwz r0, 0x0(r26)
/* 8019CB58 001816D8  90 6D 8A 7C */	stw r3, p(r0)
/* 8019CB5C 001816DC  90 16 00 00 */	stw r0, 0x0(r22)
/* 8019CB60 001816E0  90 7A 00 00 */	stw r3, 0x0(r26)
/* 8019CB64 001816E4  48 00 00 3C */	b @L_8019CBA0
@L_8019CB68:
/* 8019CB68 001816E8  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CB6C 001816EC  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CB70 001816F0  80 7A 00 00 */	lwz r3, 0x0(r26)
/* 8019CB74 001816F4  80 84 00 00 */	lwz r4, 0x0(r4)
/* 8019CB78 001816F8  7D 89 03 A6 */	mtctr r12
/* 8019CB7C 001816FC  4E 80 04 21 */	bctrl
/* 8019CB80 00181700  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CB84 00181704  40 81 00 1C */	ble @L_8019CBA0
/* 8019CB88 00181708  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CB8C 0018170C  80 7A 00 00 */	lwz r3, 0x0(r26)
/* 8019CB90 00181710  80 04 00 00 */	lwz r0, 0x0(r4)
/* 8019CB94 00181714  90 6D 8A 7C */	stw r3, p(r0)
/* 8019CB98 00181718  90 1A 00 00 */	stw r0, 0x0(r26)
/* 8019CB9C 0018171C  90 64 00 00 */	stw r3, 0x0(r4)
@L_8019CBA0:
/* 8019CBA0 00181720  28 17 00 03 */	cmplwi r23, 0x3
/* 8019CBA4 00181724  41 82 03 CC */	beq @L_8019CF70
/* 8019CBA8 00181728  80 AD 8A 78 */	lwz r5, tail(r0)
/* 8019CBAC 0018172C  38 96 00 04 */	addi r4, r22, 0x4
/* 8019CBB0 00181730  90 8D 8A 6C */	stw r4, lo(r0)
/* 8019CBB4 00181734  38 65 FF FC */	subi r3, r5, 0x4
/* 8019CBB8 00181738  90 AD 8A 74 */	stw r5, gt(r0)
/* 8019CBBC 0018173C  90 6D 8A 70 */	stw r3, hi(r0)
/* 8019CBC0 00181740  48 00 02 64 */	b @L_8019CE24
@L_8019CBC4:
/* 8019CBC4 00181744  38 E0 FF FF */	li r7, -0x1
/* 8019CBC8 00181748  38 C0 00 20 */	li r6, 0x20
/* 8019CBCC 0018174C  38 A0 00 3F */	li r5, 0x3f
/* 8019CBD0 00181750  48 00 00 3C */	b @L_8019CC0C
@L_8019CBD4:
/* 8019CBD4 00181754  7C C3 0E 71 */	srawi. r3, r6, 1
/* 8019CBD8 00181758  7C E4 B8 38 */	and r4, r7, r23
/* 8019CBDC 0018175C  38 00 00 01 */	li r0, 0x1
/* 8019CBE0 00181760  41 82 00 08 */	beq @L_8019CBE8
/* 8019CBE4 00181764  7C 60 1B 78 */	mr r0, r3
@L_8019CBE8:
/* 8019CBE8 00181768  2C 04 00 00 */	cmpwi r4, 0x0
/* 8019CBEC 0018176C  7C E0 00 30 */	slw r0, r7, r0
/* 8019CBF0 00181770  7C E7 00 38 */	and r7, r7, r0
/* 8019CBF4 00181774  41 82 00 08 */	beq @L_8019CBFC
/* 8019CBF8 00181778  7C A6 28 50 */	subf r5, r6, r5
@L_8019CBFC:
/* 8019CBFC 0018177C  2C 04 00 00 */	cmpwi r4, 0x0
/* 8019CC00 00181780  40 82 00 08 */	bne @L_8019CC08
/* 8019CC04 00181784  7C E7 34 30 */	srw r7, r7, r6
@L_8019CC08:
/* 8019CC08 00181788  7C 66 1B 78 */	mr r6, r3
@L_8019CC0C:
/* 8019CC0C 0018178C  2C 07 00 00 */	cmpwi r7, 0x0
/* 8019CC10 00181790  40 82 FF C4 */	bne @L_8019CBD4
/* 8019CC14 00181794  7C 05 E8 10 */	subfc r0, r5, r29
/* 8019CC18 00181798  54 A0 0F FE */	srwi r0, r5, 31
/* 8019CC1C 0018179C  7C 7E 01 10 */	subfe r3, r30, r0
/* 8019CC20 001817A0  20 05 00 20 */	subfic r0, r5, 0x20
/* 8019CC24 001817A4  7C 03 18 78 */	andc r3, r0, r3
/* 8019CC28 001817A8  54 60 07 FF */	clrlwi. r0, r3, 31
/* 8019CC2C 001817AC  7C 60 0E 70 */	srawi r0, r3, 1
/* 8019CC30 001817B0  7E E4 06 30 */	sraw r4, r23, r0
/* 8019CC34 001817B4  41 82 00 0C */	beq @L_8019CC40
/* 8019CC38 001817B8  7C 60 0E 70 */	srawi r0, r3, 1
/* 8019CC3C 001817BC  7F E4 00 30 */	slw r4, r31, r0
@L_8019CC40:
/* 8019CC40 001817C0  7E F7 23 96 */	divwu r23, r23, r4
/* 8019CC44 001817C4  54 83 0F FE */	srwi r3, r4, 31
/* 8019CC48 001817C8  38 04 FF FF */	subi r0, r4, 0x1
/* 8019CC4C 001817CC  7C 63 22 14 */	add r3, r3, r4
/* 8019CC50 001817D0  7E D9 B3 78 */	mr r25, r22
/* 8019CC54 001817D4  7C 63 0E 70 */	srawi r3, r3, 1
/* 8019CC58 001817D8  7C 00 B9 D6 */	mullw r0, r0, r23
/* 8019CC5C 001817DC  56 FC 10 3A */	slwi r28, r23, 2
/* 8019CC60 001817E0  54 00 10 3A */	slwi r0, r0, 2
/* 8019CC64 001817E4  7C 16 02 14 */	add r0, r22, r0
/* 8019CC68 001817E8  7C 63 B9 D6 */	mullw r3, r3, r23
/* 8019CC6C 001817EC  90 0D 8A 78 */	stw r0, tail(r0)
/* 8019CC70 001817F0  54 60 10 3A */	slwi r0, r3, 2
/* 8019CC74 001817F4  7F 56 02 14 */	add r26, r22, r0
@L_8019CC78:
/* 8019CC78 001817F8  80 6D 8A 78 */	lwz r3, tail(r0)
/* 8019CC7C 001817FC  93 2D 8A 6C */	stw r25, lo(r0)
/* 8019CC80 00181800  7C 19 18 50 */	subf r0, r25, r3
/* 8019CC84 00181804  7C 00 16 70 */	srawi r0, r0, 2
/* 8019CC88 00181808  90 6D 8A 74 */	stw r3, gt(r0)
/* 8019CC8C 0018180C  7C 80 01 94 */	addze r4, r0
/* 8019CC90 00181810  54 80 0F FE */	srwi r0, r4, 31
/* 8019CC94 00181814  90 6D 8A 70 */	stw r3, hi(r0)
/* 8019CC98 00181818  7C 00 22 14 */	add r0, r0, r4
/* 8019CC9C 0018181C  7C 00 0E 70 */	srawi r0, r0, 1
/* 8019CCA0 00181820  7C 00 BB 96 */	divwu r0, r0, r23
/* 8019CCA4 00181824  7C 17 01 D6 */	mullw r0, r23, r0
/* 8019CCA8 00181828  54 00 10 3A */	slwi r0, r0, 2
/* 8019CCAC 0018182C  7F 19 02 14 */	add r24, r25, r0
/* 8019CCB0 00181830  48 00 00 3C */	b @L_8019CCEC
@L_8019CCB4:
/* 8019CCB4 00181834  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CCB8 00181838  80 63 00 00 */	lwz r3, 0x0(r3)
/* 8019CCBC 0018183C  80 98 00 00 */	lwz r4, 0x0(r24)
/* 8019CCC0 00181840  7D 89 03 A6 */	mtctr r12
/* 8019CCC4 00181844  4E 80 04 21 */	bctrl
/* 8019CCC8 00181848  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CCCC 0018184C  40 81 00 10 */	ble @L_8019CCDC
/* 8019CCD0 00181850  80 0D 8A 70 */	lwz r0, hi(r0)
/* 8019CCD4 00181854  90 0D 8A 74 */	stw r0, gt(r0)
/* 8019CCD8 00181858  48 00 00 08 */	b @L_8019CCE0
@L_8019CCDC:
/* 8019CCDC 0018185C  41 80 00 20 */	blt @L_8019CCFC
@L_8019CCE0:
/* 8019CCE0 00181860  80 0D 8A 70 */	lwz r0, hi(r0)
/* 8019CCE4 00181864  7C 7C 00 50 */	subf r3, r28, r0
/* 8019CCE8 00181868  90 6D 8A 70 */	stw r3, hi(r0)
@L_8019CCEC:
/* 8019CCEC 0018186C  80 0D 8A 6C */	lwz r0, lo(r0)
/* 8019CCF0 00181870  7C 03 00 40 */	cmplw r3, r0
/* 8019CCF4 00181874  40 80 FF C0 */	bge @L_8019CCB4
/* 8019CCF8 00181878  48 00 00 8C */	b @L_8019CD84
@L_8019CCFC:
/* 8019CCFC 0018187C  80 8D 8A 6C */	lwz r4, lo(r0)
/* 8019CD00 00181880  48 00 00 78 */	b @L_8019CD78
@L_8019CD04:
/* 8019CD04 00181884  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CD08 00181888  80 64 00 00 */	lwz r3, 0x0(r4)
/* 8019CD0C 0018188C  80 98 00 00 */	lwz r4, 0x0(r24)
/* 8019CD10 00181890  7D 89 03 A6 */	mtctr r12
/* 8019CD14 00181894  4E 80 04 21 */	bctrl
/* 8019CD18 00181898  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CD1C 0018189C  41 80 00 50 */	blt @L_8019CD6C
/* 8019CD20 001818A0  80 CD 8A 6C */	lwz r6, lo(r0)
/* 8019CD24 001818A4  80 AD 8A 70 */	lwz r5, hi(r0)
/* 8019CD28 001818A8  80 86 00 00 */	lwz r4, 0x0(r6)
/* 8019CD2C 001818AC  80 05 00 00 */	lwz r0, 0x0(r5)
/* 8019CD30 001818B0  90 8D 8A 7C */	stw r4, p(r0)
/* 8019CD34 001818B4  90 06 00 00 */	stw r0, 0x0(r6)
/* 8019CD38 001818B8  90 85 00 00 */	stw r4, 0x0(r5)
/* 8019CD3C 001818BC  40 81 00 08 */	ble @L_8019CD44
/* 8019CD40 001818C0  90 AD 8A 74 */	stw r5, gt(r0)
@L_8019CD44:
/* 8019CD44 001818C4  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CD48 001818C8  41 81 00 08 */	bgt @L_8019CD50
/* 8019CD4C 001818CC  7C B8 2B 78 */	mr r24, r5
@L_8019CD50:
/* 8019CD50 001818D0  80 6D 8A 6C */	lwz r3, lo(r0)
/* 8019CD54 001818D4  80 0D 8A 70 */	lwz r0, hi(r0)
/* 8019CD58 001818D8  7C 83 E2 14 */	add r4, r3, r28
/* 8019CD5C 001818DC  7C 7C 00 50 */	subf r3, r28, r0
/* 8019CD60 001818E0  90 8D 8A 6C */	stw r4, lo(r0)
/* 8019CD64 001818E4  90 6D 8A 70 */	stw r3, hi(r0)
/* 8019CD68 001818E8  4B FF FF 84 */	b @L_8019CCEC
@L_8019CD6C:
/* 8019CD6C 001818EC  80 0D 8A 6C */	lwz r0, lo(r0)
/* 8019CD70 001818F0  7C 80 E2 14 */	add r4, r0, r28
/* 8019CD74 001818F4  90 8D 8A 6C */	stw r4, lo(r0)
@L_8019CD78:
/* 8019CD78 001818F8  80 6D 8A 70 */	lwz r3, hi(r0)
/* 8019CD7C 001818FC  7C 04 18 40 */	cmplw r4, r3
/* 8019CD80 00181900  41 80 FF 84 */	blt @L_8019CD04
@L_8019CD84:
/* 8019CD84 00181904  80 CD 8A 74 */	lwz r6, gt(r0)
/* 8019CD88 00181908  7C 06 C0 40 */	cmplw r6, r24
/* 8019CD8C 0018190C  7C C0 33 78 */	mr r0, r6
/* 8019CD90 00181910  40 80 00 1C */	bge @L_8019CDAC
/* 8019CD94 00181914  80 A6 00 00 */	lwz r5, 0x0(r6)
/* 8019CD98 00181918  7C 06 E2 14 */	add r0, r6, r28
/* 8019CD9C 0018191C  80 98 00 00 */	lwz r4, 0x0(r24)
/* 8019CDA0 00181920  90 AD 8A 7C */	stw r5, p(r0)
/* 8019CDA4 00181924  90 86 00 00 */	stw r4, 0x0(r6)
/* 8019CDA8 00181928  90 B8 00 00 */	stw r5, 0x0(r24)
@L_8019CDAC:
/* 8019CDAC 0018192C  7C 00 D0 40 */	cmplw r0, r26
/* 8019CDB0 00181930  41 81 00 0C */	bgt @L_8019CDBC
/* 8019CDB4 00181934  7C 19 03 78 */	mr r25, r0
/* 8019CDB8 00181938  48 00 00 10 */	b @L_8019CDC8
@L_8019CDBC:
/* 8019CDBC 0018193C  7C 03 D0 40 */	cmplw r3, r26
/* 8019CDC0 00181940  41 80 00 14 */	blt @L_8019CDD4
/* 8019CDC4 00181944  90 6D 8A 78 */	stw r3, tail(r0)
@L_8019CDC8:
/* 8019CDC8 00181948  80 0D 8A 78 */	lwz r0, tail(r0)
/* 8019CDCC 0018194C  7C 19 00 40 */	cmplw r25, r0
/* 8019CDD0 00181950  41 80 FE A8 */	blt @L_8019CC78
@L_8019CDD4:
/* 8019CDD4 00181954  92 CD 8A 6C */	stw r22, lo(r0)
/* 8019CDD8 00181958  7F 63 DB 78 */	mr r3, r27
/* 8019CDDC 0018195C  93 6D 8A 78 */	stw r27, tail(r0)
/* 8019CDE0 00181960  93 6D 8A 74 */	stw r27, gt(r0)
/* 8019CDE4 00181964  93 6D 8A 70 */	stw r27, hi(r0)
/* 8019CDE8 00181968  48 00 00 3C */	b @L_8019CE24
@L_8019CDEC:
/* 8019CDEC 0018196C  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CDF0 00181970  80 63 00 00 */	lwz r3, 0x0(r3)
/* 8019CDF4 00181974  80 9A 00 00 */	lwz r4, 0x0(r26)
/* 8019CDF8 00181978  7D 89 03 A6 */	mtctr r12
/* 8019CDFC 0018197C  4E 80 04 21 */	bctrl
/* 8019CE00 00181980  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CE04 00181984  40 81 00 10 */	ble @L_8019CE14
/* 8019CE08 00181988  80 0D 8A 70 */	lwz r0, hi(r0)
/* 8019CE0C 0018198C  90 0D 8A 74 */	stw r0, gt(r0)
/* 8019CE10 00181990  48 00 00 08 */	b @L_8019CE18
@L_8019CE14:
/* 8019CE14 00181994  41 80 00 24 */	blt @L_8019CE38
@L_8019CE18:
/* 8019CE18 00181998  80 6D 8A 70 */	lwz r3, hi(r0)
/* 8019CE1C 0018199C  38 63 FF FC */	subi r3, r3, 0x4
/* 8019CE20 001819A0  90 6D 8A 70 */	stw r3, hi(r0)
@L_8019CE24:
/* 8019CE24 001819A4  80 0D 8A 6C */	lwz r0, lo(r0)
/* 8019CE28 001819A8  7C 66 1B 78 */	mr r6, r3
/* 8019CE2C 001819AC  7C 03 00 40 */	cmplw r3, r0
/* 8019CE30 001819B0  40 80 FF BC */	bge @L_8019CDEC
/* 8019CE34 001819B4  48 00 00 8C */	b @L_8019CEC0
@L_8019CE38:
/* 8019CE38 001819B8  80 8D 8A 6C */	lwz r4, lo(r0)
/* 8019CE3C 001819BC  48 00 00 78 */	b @L_8019CEB4
@L_8019CE40:
/* 8019CE40 001819C0  81 8D 8A 68 */	lwz r12, comp(r0)
/* 8019CE44 001819C4  80 64 00 00 */	lwz r3, 0x0(r4)
/* 8019CE48 001819C8  80 9A 00 00 */	lwz r4, 0x0(r26)
/* 8019CE4C 001819CC  7D 89 03 A6 */	mtctr r12
/* 8019CE50 001819D0  4E 80 04 21 */	bctrl
/* 8019CE54 001819D4  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CE58 001819D8  41 80 00 50 */	blt @L_8019CEA8
/* 8019CE5C 001819DC  80 CD 8A 6C */	lwz r6, lo(r0)
/* 8019CE60 001819E0  80 AD 8A 70 */	lwz r5, hi(r0)
/* 8019CE64 001819E4  80 86 00 00 */	lwz r4, 0x0(r6)
/* 8019CE68 001819E8  80 05 00 00 */	lwz r0, 0x0(r5)
/* 8019CE6C 001819EC  90 8D 8A 7C */	stw r4, p(r0)
/* 8019CE70 001819F0  90 06 00 00 */	stw r0, 0x0(r6)
/* 8019CE74 001819F4  90 85 00 00 */	stw r4, 0x0(r5)
/* 8019CE78 001819F8  40 81 00 08 */	ble @L_8019CE80
/* 8019CE7C 001819FC  90 AD 8A 74 */	stw r5, gt(r0)
@L_8019CE80:
/* 8019CE80 00181A00  2C 03 00 00 */	cmpwi r3, 0x0
/* 8019CE84 00181A04  41 81 00 08 */	bgt @L_8019CE8C
/* 8019CE88 00181A08  7C BA 2B 78 */	mr r26, r5
@L_8019CE8C:
/* 8019CE8C 00181A0C  80 8D 8A 6C */	lwz r4, lo(r0)
/* 8019CE90 00181A10  80 6D 8A 70 */	lwz r3, hi(r0)
/* 8019CE94 00181A14  38 84 00 04 */	addi r4, r4, 0x4
/* 8019CE98 00181A18  38 63 FF FC */	subi r3, r3, 0x4
/* 8019CE9C 00181A1C  90 8D 8A 6C */	stw r4, lo(r0)
/* 8019CEA0 00181A20  90 6D 8A 70 */	stw r3, hi(r0)
/* 8019CEA4 00181A24  4B FF FF 80 */	b @L_8019CE24
@L_8019CEA8:
/* 8019CEA8 00181A28  80 6D 8A 6C */	lwz r3, lo(r0)
/* 8019CEAC 00181A2C  38 83 00 04 */	addi r4, r3, 0x4
/* 8019CEB0 00181A30  90 8D 8A 6C */	stw r4, lo(r0)
@L_8019CEB4:
/* 8019CEB4 00181A34  80 CD 8A 70 */	lwz r6, hi(r0)
/* 8019CEB8 00181A38  7C 04 30 40 */	cmplw r4, r6
/* 8019CEBC 00181A3C  41 80 FF 84 */	blt @L_8019CE40
@L_8019CEC0:
/* 8019CEC0 00181A40  80 AD 8A 74 */	lwz r5, gt(r0)
/* 8019CEC4 00181A44  7C 05 D0 40 */	cmplw r5, r26
/* 8019CEC8 00181A48  7C A0 2B 78 */	mr r0, r5
/* 8019CECC 00181A4C  40 80 00 20 */	bge @L_8019CEEC
/* 8019CED0 00181A50  80 85 00 00 */	lwz r4, 0x0(r5)
/* 8019CED4 00181A54  38 05 00 04 */	addi r0, r5, 0x4
/* 8019CED8 00181A58  80 7A 00 00 */	lwz r3, 0x0(r26)
/* 8019CEDC 00181A5C  90 8D 8A 7C */	stw r4, p(r0)
/* 8019CEE0 00181A60  90 65 00 00 */	stw r3, 0x0(r5)
/* 8019CEE4 00181A64  90 0D 8A 74 */	stw r0, gt(r0)
/* 8019CEE8 00181A68  90 9A 00 00 */	stw r4, 0x0(r26)
@L_8019CEEC:
/* 8019CEEC 00181A6C  7C 76 30 50 */	subf r3, r22, r6
/* 8019CEF0 00181A70  80 8D 8A 78 */	lwz r4, tail(r0)
/* 8019CEF4 00181A74  7C 63 16 70 */	srawi r3, r3, 2
/* 8019CEF8 00181A78  7C A3 01 94 */	addze r5, r3
/* 8019CEFC 00181A7C  7C 60 20 50 */	subf r3, r0, r4
/* 8019CF00 00181A80  7C 63 16 70 */	srawi r3, r3, 2
/* 8019CF04 00181A84  7C 63 01 94 */	addze r3, r3
/* 8019CF08 00181A88  7C 05 18 00 */	cmpw r5, r3
/* 8019CF0C 00181A8C  40 80 00 1C */	bge @L_8019CF28
/* 8019CF10 00181A90  90 CD 8A 6C */	stw r6, lo(r0)
/* 8019CF14 00181A94  7C C4 33 78 */	mr r4, r6
/* 8019CF18 00181A98  7E C3 B3 78 */	mr r3, r22
/* 8019CF1C 00181A9C  92 CD 8A 70 */	stw r22, hi(r0)
/* 8019CF20 00181AA0  7C 16 03 78 */	mr r22, r0
/* 8019CF24 00181AA4  48 00 00 14 */	b @L_8019CF38
@L_8019CF28:
/* 8019CF28 00181AA8  90 8D 8A 6C */	stw r4, lo(r0)
/* 8019CF2C 00181AAC  7C 03 03 78 */	mr r3, r0
/* 8019CF30 00181AB0  90 CD 8A 78 */	stw r6, tail(r0)
/* 8019CF34 00181AB4  90 0D 8A 70 */	stw r0, hi(r0)
@L_8019CF38:
/* 8019CF38 00181AB8  80 0D 8A 78 */	lwz r0, tail(r0)
/* 8019CF3C 00181ABC  7C 04 18 40 */	cmplw r4, r3
/* 8019CF40 00181AC0  7C 16 00 50 */	subf r0, r22, r0
/* 8019CF44 00181AC4  7C 00 16 70 */	srawi r0, r0, 2
/* 8019CF48 00181AC8  7C A0 01 94 */	addze r5, r0
/* 8019CF4C 00181ACC  3A E5 00 01 */	addi r23, r5, 0x1
/* 8019CF50 00181AD0  40 81 00 18 */	ble @L_8019CF68
/* 8019CF54 00181AD4  7C 03 20 50 */	subf r0, r3, r4
/* 8019CF58 00181AD8  7C 00 16 70 */	srawi r0, r0, 2
/* 8019CF5C 00181ADC  7C 80 01 94 */	addze r4, r0
/* 8019CF60 00181AE0  38 84 00 01 */	addi r4, r4, 0x1
/* 8019CF64 00181AE4  4B FF FA 71 */	bl fsort
@L_8019CF68:
/* 8019CF68 00181AE8  28 17 00 01 */	cmplwi r23, 0x1
/* 8019CF6C 00181AEC  41 81 FA 8C */	bgt @L_8019C9F8
@L_8019CF70:
/* 8019CF70 00181AF0  BA C1 00 08 */	lmw r22, 0x8(r1)
/* 8019CF74 00181AF4  80 01 00 34 */	lwz r0, 0x34(r1)
/* 8019CF78 00181AF8  7C 08 03 A6 */	mtlr r0
/* 8019CF7C 00181AFC  38 21 00 30 */	addi r1, r1, 0x30
/* 8019CF80 00181B00  4E 80 00 20 */	blr
}
#endif

void qqsort(char* list, size_t nel, size_t size, s32 (*compare)( void*,  void*)) {
    char* dst;      /* r27 */
    char** index;   /* r26 */
    u32 i;        /* r25 */
    char** slot;  /* r22 */
    char* current;      /* r21 */
    u32 j;
    char** ptr; /* r4  */
    char* src;   /* r5  */
    char** tbl = tmp0; /* r24 */
    char* buffer = tmp1;      /* r23 */

    // had to make the japanese strings escape sequences so they would compile correctly
    if (nel >= 0xC00U) {
        __assert2("system.c", 0x216, "nel < MAX_ELEMENT", "\x97\x76\x91\x66\x90\x94\x82\xAA\x91\xBD\x82\xB7\x82\xAC\x82\xC4\x83\x6F\x83\x62\x83\x74\x83\x40\x82\xAA\x91\xAB\x82\xE8\x82\xDC\x82\xB9\x82\xF1");
    }
    if (size >= 0x40U) {
        __assert2("system.c", 0x217, "size < MAX_ELEMENT_SIZE", "\x82\x50\x97\x76\x91\x66\x82\xCC\x83\x54\x83\x43\x83\x59\x82\xAA\x91\xE5\x82\xAB\x82\xAD\x82\xC4\x83\x6F\x83\x62\x83\x74\x83\x40\x82\xAA\x91\xAB\x82\xE8\x82\xDC\x82\xB9\x82\xF1");
    }

    
    comp = compare;
    
    if ((u32)nel <= 1) {
        return;
    }

    src = (char*)list;
    ptr = tbl;
    j = 0;
    while (j++ < nel) {
        *ptr++ = src;
        src += size;
    }

    fsort(tbl, (u32)nel);

    dst = list;
    index = tbl;
    i = 0;
    while (i++ < nel) {
        if (*index) {
            slot = index;
            if (*slot != dst) {
                memcpy(buffer, current = dst, size);
                do {
                    memcpy(current, *slot, size);
                    current = *slot;
                    *slot = NULL;
                    slot = &tbl[(u32)(current - (char*)list) / size];
                } while (*slot != dst);
                memcpy(current, buffer, size);
                *slot = NULL;
            }
        }
        dst += size;
        index++;
    }   
}

static u32 _rand_advance()
{
    randomSeed = randomSeed * 0x5d588b65 + 1;
    return randomSeed;
}

static f32 _frand()
{
    return irand(SYSTEM_RAND_MAX) / (f32) SYSTEM_RAND_MAX;
}

static s32 _rand(s32 max) // always inlined
{
    u32 divisor;
    u32 res;

    divisor = 0xffffffff;
    divisor /= (max + 1);
    if (divisor < 1)
        divisor = 1;

    do
    {
        res = _rand_advance() / divisor;
    }
    while (res >= max + 1);

    return (s32) res;
}

s32 rand()
{
    return irand(SYSTEM_RAND_MAX);
}

s32 irand(s32 max)
{
    // This isn't converted back to being negative on return
    max = abs(max);

    if (max == 0)
    {
        // 0 will always result in zero
        return 0;
    }
    else if (max == 1)
    {
        // Special case for 1
        // 0-500 is 0, 501-1000 is 1
        if (_rand(1000) <= 500)
            return 0;
        else
            return 1;
    }
    else if (max == 100)
    {
        // Special case for 100
        // Selected from 0-1009 and divided by 10 (rounding down)
        return _rand(1009) / 10;
    }
    else
    {
        // Calculate value in requested range
        return _rand(max);
    }
}

f32 frand(f32 limit)
{
    return limit * _frand();
}

void sysRandInit()
{
    randomSeed = (u32) OSGetTime();
}

u16 sysGetToken()
{
    static u16 token = 0;
    static u16 pad1;
    static u32 pad2;

    if (++token >= 0xe000)
        token = 0;

    return token;
}

void sysWaitDrawSync()
{
    u16 curToken;
    OSTick startTick;

    curToken = sysGetToken();
    startTick = OSGetTick();

    if (__mapdrv_make_dl)
        return;

    GXSetDrawSync(curToken);
    while (GXReadDrawSync() != curToken)
    {
        if (OSTicksToMilliseconds(OSGetTick() - startTick) > 100)
            break;
    }
}

// The use of r11/12 and placement of the return 1 pretty much guarantee inline asm
asm s32 memcmp_as4(register const void * a, register const void * b, register u32 n)
{
    // clang-format off

    // Offset a & b for lwzu
    // Divide n by 4 and move to count register
    subi a, a, 4
    srwi n, n, 2
    subi b, b, 4
    mtctr n

    // Run n/4 times
top:
    // Compare a[i] to b[i]
    lwzu r11, 4 (a)
    lwzu r12, 4 (b)
    cmplw r11, r12
    bne diff

    bdnz top

    // Return 0
    li r3, 0
    blr

    // Return 1
diff:
    li r3, 1
    blr

    // clang-format on
}

// The use of r11/12 pretty much guarantees inline asm
asm void memcpy_as4(register void * dest, register const void * source, register u32 n)
{
    // clang-format off

    // Offset dest & source for stwu/lwzu
    // Divide n by 4 and move to count register
    subi dest, dest, 4
    srwi n, n, 2
    subi source, source, 4
    mtctr n

    // Run n/4 times
top:
    // Copy source[i] to dest[i]
    lwzu r11, 4 (source)
    stwu r11, 4 (dest)

    bdnz top

    blr

    // clang-format on
}

void mtxGetRotationElement(Mtx34 src, Mtx34 dest, char axis1, char axis2)
{
    Vec3 vecX, vecY, vecZ;

    switch (axis1)
    {
        case 'x':
        case 'X':
            vecX.x = src[0][0];
            vecX.y = src[1][0];
            vecX.z = src[2][0];
            PSVECNormalize(&vecX, &vecX);

            switch (axis2)
            {
                case 'z':
                case 'Z':
                    vecZ.x = src[0][2];
                    vecZ.y = src[1][2];
                    vecZ.z = src[2][2];
                    PSVECNormalize(&vecZ, &vecZ);
                    PSVECCrossProduct(&vecZ, &vecX, &vecY);
                    PSVECCrossProduct(&vecX, &vecY, &vecZ);
                    break;

                default:
                    vecY.x = src[0][1];
                    vecY.y = src[1][1];
                    vecY.z = src[2][1];
                    PSVECNormalize(&vecY, &vecY);
                    PSVECCrossProduct(&vecX, &vecY, &vecZ);
                    PSVECCrossProduct(&vecZ, &vecX, &vecY);
                    break;
            }
            break;

        case 'y':
        case 'Y':
            vecY.x = src[0][1];
            vecY.y = src[1][1];
            vecY.z = src[2][1];
            PSVECNormalize(&vecY, &vecY);

            switch (axis2)
            {
                case 'x':
                case 'X':
                    vecX.x = src[0][0];
                    vecX.y = src[1][0];
                    vecX.z = src[2][0];
                    PSVECNormalize(&vecX, &vecX);
                    PSVECCrossProduct(&vecX, &vecY, &vecZ);
                    PSVECCrossProduct(&vecY, &vecZ, &vecX);
                    break;

                default:
                    vecZ.x = src[0][2];
                    vecZ.y = src[1][2];
                    vecZ.z = src[2][2];
                    PSVECNormalize(&vecZ, &vecZ);
                    PSVECCrossProduct(&vecY, &vecZ, &vecX);
                    PSVECCrossProduct(&vecX, &vecY, &vecZ);
                    break;
            }
            break;

        default:
            vecZ.x = src[0][2];
            vecZ.y = src[1][2];
            vecZ.z = src[2][2];
            PSVECNormalize(&vecZ, &vecZ);

            switch (axis2)
            {
                case 'y':
                case 'Y':
                    vecY.x = src[0][1];
                    vecY.y = src[1][1];
                    vecY.z = src[2][1];
                    PSVECNormalize(&vecY, &vecY);
                    PSVECCrossProduct(&vecY, &vecZ, &vecX);
                    PSVECCrossProduct(&vecZ, &vecX, &vecY);
                    break;

                default:
                    vecX.x = src[0][0];
                    vecX.y = src[1][0];
                    vecX.z = src[2][0];
                    PSVECNormalize(&vecX, &vecX);
                    PSVECCrossProduct(&vecZ, &vecX, &vecY);
                    PSVECCrossProduct(&vecY, &vecZ, &vecX);
                    break;
            }
            break;
    }

    dest[0][0] = vecX.x;
    dest[1][0] = vecX.y;
    dest[2][0] = vecX.z;
    dest[0][1] = vecY.x;
    dest[1][1] = vecY.y;
    dest[2][1] = vecY.z;
    dest[0][2] = vecZ.x;
    dest[1][2] = vecZ.y;
    dest[2][2] = vecZ.z;
    dest[0][3] = 0.0f;
    dest[1][3] = 0.0f;
    dest[2][3] = 0.0f;
}

void mtxGetScaleElement(Mtx34 mtx, Mtx34 out)
{
    Vec3 sp38;
    Vec3 vecX;
    Vec3 vecY;
    Vec3 vecZ;
    Vec3 sp8;

    f32 mag;
    f32 scale;

    vecX.x = mtx[0][0];
    vecX.y = mtx[1][0];
    vecX.z = mtx[2][0];

    mag = PSVecSquareMag(&vecX);
    if (mag > 1.0e-10f)
    {
        scale = sqrtf(1.0f / mag);
        out[0][0] = 1.0f / scale;
        PSVECScale(&vecX, &vecX, scale);

        vecY.x = mtx[0][1];
        vecY.y = mtx[1][1];
        vecY.z = mtx[2][1];
        sp38.x = PSVECDotProduct(&vecX, &vecY);
        PSVECScale(&vecX, &sp8, sp38.x);
        PSVECSubtract(&vecY, &sp8, &vecY);

        mag = PSVecSquareMag(&vecY);
        if (mag > 1.0e-10f)
        {
            scale = sqrtf(1.0f / mag);
            out[0][1] = 1.0f / scale;
            sp38.x *= scale;
            PSVECScale(&vecY, &vecY, scale);

            vecZ.x = mtx[0][2];
            vecZ.y = mtx[1][2];
            vecZ.z = mtx[2][2];
            sp38.z = PSVECDotProduct(&vecY, &vecZ);
            PSVECScale(&vecY, &sp8, sp38.z);
            PSVECSubtract(&vecZ, &sp8, &vecZ);

            sp38.y = PSVECDotProduct(&vecX, &vecZ);
            PSVECScale(&vecX, &sp8, sp38.y);
            PSVECSubtract(&vecZ, &sp8, &vecZ);

            mag = PSVecSquareMag(&vecZ);
            if (mag > 1.0e-10f)
            {
                out[0][2] = sqrtf(mag);
                PSVECCrossProduct(&vecY, &vecZ, &sp8);
                if (PSVECDotProduct(&vecX, &sp8) < 0.0f)
                {
                    out[0][0] *= -1.0f;
                    out[0][1] *= -1.0f;
                    out[0][2] *= -1.0f;
                }
            }
            else
            {
                out[0][2] = 0.0f;
            }
        }
        else
        {
            out[0][1] = 0.0f;
            vecZ.x = mtx[0][2];
            vecZ.y = mtx[1][2];
            vecZ.z = mtx[2][2];
            sp38.y = PSVECDotProduct(&vecX, &vecZ);
            PSVECScale(&vecX, &sp8, sp38.y);
            PSVECSubtract(&vecZ, &sp8, &vecZ);

            mag = PSVecSquareMag(&vecZ);
            if (mag > 1.0e-10f)
                out[0][2] = sqrtf(mag);
            else
                out[0][2] = 0.0f;
        }
    }
    else
    {
        out[0][0] = 0.0f;
        vecY.x = mtx[0][1];
        vecY.y = mtx[1][1];
        vecY.z = mtx[2][1];

        mag = PSVecSquareMag(&vecY);
        if (mag > 1.0e-10f)
        {
            scale = sqrtf(1.0f / mag);
            out[0][1] = 1.0f / scale;
            PSVECScale(&vecY, &vecY, scale);

            vecZ.x = mtx[0][2];
            vecZ.y = mtx[1][2];
            vecZ.z = mtx[2][2];
            sp38.z = PSVECDotProduct(&vecY, &vecZ);
            PSVECScale(&vecY, &sp8, sp38.z);
            PSVECSubtract(&vecZ, &sp8, &vecZ);

            out[0][2] = PSVecMag(&vecZ);
        }
        else
        {
            out[0][1] = 0.0f;
            vecZ.x = mtx[0][2];
            vecZ.y = mtx[1][2];
            vecZ.z = mtx[2][2];

            out[0][2] = PSVecMag(&vecZ);
        }
    }
}

s32 sysMsec2Frame(s32 msec)
{
    return (msec * gp->fps) / 1000;
}

// Probably fake
static f32 unkInline1(f32 progress, f32 progressMax)
{
    return cosf((3.141592f * progress) / progressMax);
}
static f32 unkInline2(f32 progress, f32 progressMax)
{
    return cosf((1.570796f * progress) / progressMax);
}

f32 intplGetValue(s32 mode, f32 min, f32 max, s32 progress, s32 progressMax)
{
    f32 absMag;
    f32 progressf;
    f32 progressMaxf;
    f32 progressLeft;

    if (progressMax == 0)
        return max;

    progressf = progress;
    progressMaxf = progressMax;
    switch (mode)
    {
        case INTPL_MODE_LINEAR:
            return min + ((progressf * (max - min)) / progressMaxf);

        case INTPL_MODE_QUADRATIC_IN:
            return min + ((SQUARE(progressf) * (max - min)) / SQUARE(progressMaxf));

        case INTPL_MODE_CUBIC_IN:
            return min + ((CUBE(progressf) * (max - min)) / CUBE(progressMaxf));

        case INTPL_MODE_QUARTIC_IN:
            return min + ((QUART(progressf) * (max - min)) / QUART(progressMaxf));

        case INTPL_MODE_COS_SLOW_OVERSHOOT:
            return max -
                   (((progressMaxf - progressf) *
                     ((progressMaxf - progressf) *
                      ((max - min) * cosf(4.0f * (3.141592f * (progressf / progressMaxf)))))) /
                    SQUARE(progressMaxf));

        case INTPL_MODE_COS_FAST_OVERSHOOT:
            return max - (((progressMaxf - progressf) *
                           ((progressMaxf - progressf) *
                            ((max - min) *
                             cosf((4.0f * (3.141592f * (SQUARE(progressf) / progressMaxf))) /
                                  ((15.0f * progressMaxf) / 100.0f))))) /
                          (progressMaxf * progressMaxf));

        case INTPL_MODE_9:
            return max -
                   ((progressf *
                     (progressf * ((max - min) *
                                   cosf((4.0f * (3.141592f * (SQUARE(progressf) / progressMaxf))) /
                                        ((15.0f * progressMaxf) / 100.0f))))) /
                    (progressMaxf * progressMaxf));

        case INTPL_MODE_QUADRATIC_OUT:
            progressLeft = progressMaxf - progressf;
            return min + (max - min) -
                   ((SQUARE(progressLeft) * (max - min)) / SQUARE(progressMaxf));

        case INTPL_MODE_CUBIC_OUT:
            progressLeft = progressMaxf - progressf;
            return (min + (max - min)) - ((CUBE(progressLeft) * (max - min)) / CUBE(progressMaxf));

        case INTPL_MODE_QUARTIC_OUT:
            progressLeft = progressMaxf - progressf;
            return (min + (max - min)) -
                   ((QUART(progressLeft) * (max - min)) / QUART(progressMaxf));

        case INTPL_MODE_COS_BOUNCE:
            absMag = ((progressMaxf - progressf) *
                      ((progressMaxf - progressf) *
                       cosf((4.0f * (3.141592f * (SQUARE(progressf) / progressMaxf)) /
                             ((40.0f * progressMaxf) / 100.0f))))) /
                     SQUARE(progressMaxf);
            if (absMag < 0.0f)
                absMag = -absMag;
            return -((absMag * (max - min)) - max);

        case INTPL_MODE_COS_IN_OUT:
            return ((max - min) * (1.0f - unkInline1(progressf, progressMaxf)) / 2.0f) + min;

        case INTPL_MODE_SIN_OUT:
            return ((max - min) * sinf((1.570796f * progressf) / progressMaxf)) + min;

        case INTPL_MODE_COS_IN:
            return ((max - min) * (1.0f - unkInline2(progressf, progressMaxf))) + min;

        default:
            return ((IntplUserFunc *) mode)(progress, progressMax, min, max);
    }
}
}
