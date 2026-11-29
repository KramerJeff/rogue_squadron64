#include "common.h"

#include "PR/os.h"

#include "main/02420.h"
#include "main/033C0.h"
#include "main/06560.h"
#include "main/08120.h"
#include "zlib/adler32.h"
#include "save.h"

extern void *gSaveDataBuffer;

/* Interim BSS externs (the save-data / Controller Pak state owned by initSaveData). */
extern s32 gSaveDataBodySize;
extern s32 D_main_bss_801126C4;
extern s32 D_main_bss_801126C8;
extern OSMesgQueue *D_main_bss_801126E0;
extern OSPfs D_main_bss_80112730[];
extern s32 D_main_bss_80112720;
extern s32 (*D_main_bss_801126F0)(s32);
extern u8 *D_main_bss_801126E4;
extern u8 D_main_bss_801126EC;
extern u8 D_main_bss_801126ED;
extern u8 D_main_bss_8011272C;
extern u8 D_main_bss_80112700[];
extern OSMesgQueue gSIEventMesgQueue;
extern u8 gControllerBits[];
extern OSContStatus gControllerStatuses[];
extern OSContStatus *D_main_bss_801126E8;

/* Header + body checksum block that precedes each saved copy of the save body. */
struct SaveCopyHeader {
    /* 0x00 */ u32 bodyChecksum;
    /* 0x04 */ u32 headerChecksum;
};

void *memcpy(void *, const void *, u32);
s32 writeSaveDataBodyToEeprom(u32, s32, void *, s32);
s32 writeSaveBodyToEeprom(u32, s32, void *, void *, s32);
void copySaveUnk08(u32, u8 *);


s32 initMemoryPack(s32 slot) {
    s32 result;
    s32 cbRet;

restart:
    result = 0;
    if (((*D_main_bss_801126E4 >> slot) & 1) != 0) {

        if ((D_main_bss_801126E8[slot].type & 5) == 5) {
            switch (osPfsInitPak(D_main_bss_801126E0, &D_main_bss_80112730[slot], slot)) {
            case 1:
                osContStartQuery(D_main_bss_801126E0);
                osRecvMesg(D_main_bss_801126E0, NULL, OS_MESG_BLOCK);
                osContGetQuery(D_main_bss_801126E8);
                if (D_main_bss_801126E8[slot].errno == 8) {
                    goto notPresent;
                }
                result = 1;
                break;
            case 2:
                result = 7;
                break;
            case 4:
                result = 9;
                break;
            case 10:
                cbRet = 0;
                if (D_main_bss_801126F0 != NULL) {
                    cbRet = D_main_bss_801126F0(8);
                }
                switch (cbRet) {
                case 1:
                    goto restart;
                case 0:
                    goto zero;
                case 2:
                    osPfsRepairId(&D_main_bss_80112730[slot]);
                    goto restart;
                }
                break;
            case 0:
zero:
                return 0;
            case 11:
                if (D_main_bss_801126F0 != NULL) {
                    D_main_bss_801126F0(0xD);
                }
                return 0xD;
            default:
                break;
            }
            cbRet = 0;
            if (D_main_bss_801126F0 != NULL) {
                cbRet = D_main_bss_801126F0(result);
            }
            if (cbRet == 0) {
                return result;
            }
            if (cbRet < 0) {
                goto done;
            }
            if (cbRet >= 3) {
                goto done;
            }
            goto restart;
        } else {
            if (D_main_bss_801126F0 != NULL) {
                D_main_bss_801126F0(0xC);
            }
            return 0xC;
        }
    } else {
notPresent:
        if (D_main_bss_801126F0 != NULL) {
            D_main_bss_801126F0(0xB);
        }
        return 0xB;
    }
done:
    return result;
}

INCLUDE_ASM("asm/nonmatchings/main/06560", writeSaveBodyToEeprom);

#if 0
// NON_MATCHING: score 24 - tail layout: the shared retry/return blocks after the callback switch and one early-return move differ; result is initialised to 0 here, the original leaves it unset for osPfsAllocateFile codes 6 and >= 10
s32 writeSaveBodyToEeprom(u32 slot, s32 rec, void *hdr, void *body, s32 size) {
    s32 result = 0;
    s32 initResult;
    s32 cbRet;
    struct SaveCopyHeader *buf;
    u8 *bodyDst;
    u8 *hdrDst;
    u8 ext[4];
    s32 fileNo;
    u32 fileSize;

restart:
    initResult = initMemoryPack(slot);
    if (initResult != 0) {
        return initResult;
    }
    rs_memset(ext, 0, 4);
    if (rec != 0) {
        ext[0] = rec + 0x11;
    } else {
        ext[0] = 0;
    }
    fileSize = (size + 0x117) & ~0xFF;
allocate:
    switch (osPfsAllocateFile(&D_main_bss_80112730[slot], gGamesaveAsset.company_code, gGamesaveAsset.game_code,
                              (u8 *)gGamesaveAsset.game_name, ext, fileSize, &fileNo)) {
    case 0:
        result = 0;
        break;
    case 1:
        osContStartQuery(D_main_bss_801126E0);
        osRecvMesg(D_main_bss_801126E0, NULL, OS_MESG_BLOCK);
        osContGetQuery(D_main_bss_801126E8);
        if (D_main_bss_801126E8[slot].errno == 8) {
            if (D_main_bss_801126F0 != NULL) {
                D_main_bss_801126F0(0xB);
            }
            return 0xB;
        }
        result = 1;
        break;
    case 2:
        result = 7;
        break;
    case 3:
    case 4:
    case 5:
        result = 9;
        break;
    case 7:
    case 8:
        result = 2;
        break;
    case 9:
        result = 6;
        break;
    }
    if (result != 0) {
        cbRet = D_main_bss_801126F0 != NULL ? D_main_bss_801126F0(result) : 0;
        switch (result) {
        case 1:
        case 9:
            if (cbRet != 0) {
                goto allocate;
            }
            return result;
        case 6:
            if (cbRet == 0) {
                break;
            }
            if (osPfsDeleteFile(&D_main_bss_80112730[slot], gGamesaveAsset.company_code,
                                gGamesaveAsset.game_code, (u8 *)gGamesaveAsset.game_name, ext) == 0) {
                goto restart;
            }
            result = 5;
            if (D_main_bss_801126F0 != NULL) {
                D_main_bss_801126F0(result);
                return result;
            }
            break;
        case 7:
retry:
            if (cbRet != 0) {
                goto restart;
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 8:
        default:
            break;
        }
        return result;
    }
    buf = gSaveDataBuffer;
    rs_memset(buf, 0, fileSize);
    bodyDst = (u8 *)buf + 0x18;
    memcpy(bodyDst, body, size);
    hdrDst = (u8 *)buf + 8;
    memcpy(hdrDst, hdr, 0x10);
    buf->headerChecksum = adler32(adler32(0, NULL, 0), hdrDst, 0x10);
    buf->bodyChecksum = adler32(adler32(0, NULL, 0), bodyDst, D_main_bss_801126C8);
    if (osPfsReadWriteFile(&D_main_bss_80112730[slot], fileNo, 1, 0, fileSize, gSaveDataBuffer) != 0) {
        result = 5;
        cbRet = D_main_bss_801126F0 != NULL ? D_main_bss_801126F0(result) : 0;
        goto retry;
    }
    return initResult;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/06560", writeSaveDataBodyToEeprom);

#if 0
// NON_MATCHING: score 10 - initResult/fileSize swap s3/s4 and one extra early-return move; result is initialised to 0 here, the original leaves it unset for osPfsFindFile codes >= 6 (returns the caller's s1)
s32 writeSaveDataBodyToEeprom(u32 slot, s32 rec, void *dest, s32 size) {
    s32 result = 0;
    u32 fileSize;
    s32 initResult;
    s32 cbRet;
    struct SaveCopyHeader *buf;
    u8 *body;
    u8 ext[4];
    s32 fileNo;

restart:
    initResult = initMemoryPack(slot);
    if (initResult != 0) {
        return initResult;
    }
    rs_memset(ext, 0, 4);
    if (rec != 0) {
        ext[0] = rec + 0x11;
    } else {
        ext[0] = 0;
    }
    fileSize = (size + 0x117) & ~0xFF;
    switch (osPfsFindFile(&D_main_bss_80112730[slot], gGamesaveAsset.company_code, gGamesaveAsset.game_code,
                          (u8 *)gGamesaveAsset.game_name, ext, &fileNo)) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 1;
        osContStartQuery(D_main_bss_801126E0);
        osRecvMesg(D_main_bss_801126E0, NULL, OS_MESG_BLOCK);
        osContGetQuery(D_main_bss_801126E8);
        if (D_main_bss_801126E8[slot].errno == 8) {
            result = 0xB;
        }
        break;
    case 2:
        result = 7;
        break;
    case 3:
    case 4:
        result = 9;
        break;
    case 5:
        result = 3;
        break;
    }
    if (result != 0) {
        return result;
    }
    if (osPfsReadWriteFile(&D_main_bss_80112730[slot], fileNo, 0, 0, fileSize, gSaveDataBuffer) != 0) {
        result = 4;
        cbRet = D_main_bss_801126F0 != NULL ? D_main_bss_801126F0(result) : 0;
        if (cbRet != 0) {
            goto restart;
        }
        return result;
    }
    buf = gSaveDataBuffer;
    if (buf->headerChecksum != adler32(adler32(0, NULL, 0), (u8 *)buf + 8, 0x10)) {
        return 4;
    }
    body = (u8 *)buf + 0x18;
    if (buf->bodyChecksum != adler32(adler32(0, NULL, 0), body, D_main_bss_801126C8)) {
        return 4;
    }
    memcpy(dest, body, size);
    return initResult;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/06560", copySaveUnk08);

#if 0
// NON_MATCHING: score 12 - structure matches; the loop counter and the dest+i*16 pointer get swapped s2/s3
void copySaveUnk08(u32 slot, u8 *dest) {
    OSPfs *pfs;
    struct SaveCopyHeader *buf;
    u8 *hdr;
    u8 ext[4];
    s32 fileNo;
    s32 i;

    for (i = 0; i < gGamesaveAsset.data_copy_count; i++) {
        pfs = &D_main_bss_80112730[slot];
        if (initMemoryPack(slot) == 0) {
            rs_memset(ext, 0, 4);
            ext[0] = i != 0 ? i + 0x11 : 0;
            if (osPfsFindFile(pfs, gGamesaveAsset.company_code, gGamesaveAsset.game_code,
                              (u8 *)gGamesaveAsset.game_name, ext, &fileNo) == 0
                && osPfsReadWriteFile(pfs, fileNo, 0, 0, 0x20, gSaveDataBuffer) == 0) {
                buf = gSaveDataBuffer;
                hdr = (u8 *)buf + 8;
                if (buf->headerChecksum == adler32(adler32(0, NULL, 0), hdr, 0x10)) {
                    memcpy(dest + i * 0x10, hdr, 0x10);
                    continue;
                }
            }
            rs_memset(dest + i * 0x10, 0, 0x10);
        }
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/06560", initSaveData);

#if 0
// NON_MATCHING: score 32 - first write-failure callback block is merged differently, tmp/asset-pointer s2/s3 swapped, gcc caches the lui of D_main_bss_801126F0 in s1
u8 initSaveData(void *asset, s32 (*callback)(s32)) {
    u32 hdr[8];
    u8 *tmp;
    s32 i;
    s32 r;
    s32 cbRet;
    u8 *rec;
    s32 off;

    D_main_bss_801126F0 = callback;
    memcpy(&gGamesaveAsset, asset, 0x20);
    D_main_bss_8011272C = 1;
    D_main_bss_801126E0 = &gSIEventMesgQueue;
    D_main_bss_801126E4 = gControllerBits;
    D_main_bss_801126E8 = gControllerStatuses;
    gSaveDataBodySize = gGamesaveAsset.save_data_size + 0x18;
    gSaveDataBuffer = rs_malloc(gGamesaveAsset.save_data_size + 0x118, 0x81);
    D_main_bss_80112720 = gGamesaveAsset.save_file_size != 0 ? 1 : 2;
    waitForSerialIdle();
    D_main_bss_801126EC = osEepromProbe(D_main_bss_801126E0) != 0;
    releaseSerialLock();
    if (gGamesaveAsset.save_file_size == 0) {
        goto done;
    }
    if (D_main_bss_801126EC == 0) {
        if (D_main_bss_801126F0 != NULL) {
            D_main_bss_801126F0(8);
        }
        return 0;
    }
    if (D_main_bss_801126EC != 1) {
        goto done;
    }
    hdr[1] = 0xF5F5F5F5;
    hdr[5] = 0x47414D45;
    hdr[2] = 0x47535953;
    hdr[3] = 0xAAAAAAAA;
    hdr[7] = 0x55555555;
    hdr[6] = ((u16)gGamesaveAsset.save_data_size << 16) | gGamesaveAsset.data_copy_count;
    hdr[0] = adler32(adler32(0, NULL, 0), (u8 *)&hdr[1], 0xC);
    hdr[4] = adler32(adler32(0, NULL, 0), (u8 *)&hdr[5], 0xC);
readHeader:
    waitForSerialIdle();
    r = osEepromLongRead(D_main_bss_801126E0, 0, D_main_bss_80112700, 0x20);
    releaseSerialLock();
    if (r != 0) {
        cbRet = 0;
        if (D_main_bss_801126F0 != NULL) {
            cbRet = D_main_bss_801126F0(9);
        }
        if (cbRet == 1) {
            goto readHeader;
        }
        D_main_bss_801126EC = 0;
        D_main_bss_80112720 = 2;
        return 0;
    }
    if (bcmp(hdr, D_main_bss_80112700, 0x20) != 0) {
        cbRet = 0;
        if (D_main_bss_801126F0 != NULL) {
            cbRet = D_main_bss_801126F0(8);
        }
        if (cbRet == 1) {
            goto readHeader;
        }
        if (cbRet == 2) {
            if (gGamesaveAsset.save_file_size < gGamesaveAsset.data_copy_count * gSaveDataBodySize + 0x20) {
                if (D_main_bss_801126F0 != NULL) {
                    D_main_bss_801126F0(2);
                }
                return 0;
            }
            tmp = rs_malloc(gGamesaveAsset.save_file_size, 8);
            rs_memset(tmp, 0, gGamesaveAsset.save_file_size);
            i = 0;
            if (gGamesaveAsset.data_copy_count != 0) {
                do {
                    off = i * (gGamesaveAsset.save_data_size + 0x18) + 0x20;
                    rec = tmp + off;
                    ((u32 *)rec)[1] = adler32(adler32(0, NULL, 0), rec + 8, 0x10);
                    ((u32 *)rec)[0] = adler32(adler32(0, NULL, 0), rec + 0x18, gGamesaveAsset.save_data_size);
                    i++;
                } while (i < gGamesaveAsset.data_copy_count);
            }
writeHeader:
            waitForSerialIdle();
            if (osEepromLongWrite(D_main_bss_801126E0, 0, tmp, D_main_bss_801126C4) != 0) {
                releaseSerialLock();
                cbRet = 0;
                if (D_main_bss_801126F0 != NULL) {
                    cbRet = D_main_bss_801126F0(9);
                }
            } else {
                r = osEepromLongWrite(D_main_bss_801126E0, 0, (u8 *)hdr, 0x20);
                releaseSerialLock();
                if (r == 0) {
                    goto writeOk;
                }
                cbRet = 0;
                if (D_main_bss_801126F0 != NULL) {
                    cbRet = D_main_bss_801126F0(9);
                }
            }
            if (cbRet == 1) {
                goto writeHeader;
            }
            D_main_bss_801126EC = 0;
            D_main_bss_80112720 = 2;
            rs_free(tmp);
            return 0;
writeOk:
            rs_free(tmp);
            goto readHeader;
        }
        return 0;
    }
done:
    D_main_bss_801126ED = 0;
    return 1;
}
#endif

s32 freeSaveDataBuffer(void) {
    rs_free(gSaveDataBuffer);
    return 1;
}

void setSaveDataCallback(void *arg0) {
    D_main_bss_801126F0 = (s32 (*)(s32))arg0;
}

s32 saveLoadDispatcher(s32 mode, u32 slot, s32 rec, void *hdr, void *body, s32 size) {
    s32 result; /* left unset as in the original: only the default of the mode switch returns it
                 * unset, and every caller passes mode 1 or 2 */
    struct SaveCopyHeader *buf;
    u8 *bodyDst;
    u8 *hdrDst;

    if (mode == 0) {
        mode = D_main_bss_80112720;
    }
    waitForSerialIdle();
    switch (mode) {
    case 1:
        buf = gSaveDataBuffer;
        rs_memset((u8 *)buf, 0, gSaveDataBodySize);
        bodyDst = (u8 *)buf + 0x18;
        memcpy(bodyDst, body, size);
        hdrDst = (u8 *)buf + 8;
        memcpy(hdrDst, hdr, 0x10);
        buf->headerChecksum = adler32(adler32(0, NULL, 0), hdrDst, 0x10);
        buf->bodyChecksum = adler32(adler32(0, NULL, 0), bodyDst, D_main_bss_801126C8);
        result = 0;
        osEepromLongWrite(D_main_bss_801126E0, ((u32)(rec * gSaveDataBodySize + 0x20) >> 3) & 0xFF,
                          gSaveDataBuffer, gSaveDataBodySize);
        break;
    case 2:
        if (slot >= 4) {
            return 0xA;
        }
        result = writeSaveBodyToEeprom(slot, rec, hdr, body, size);
        break;
    }
    releaseSerialLock();
    return result;
}

s32 loadOrSaveEepromRecord(s32 mode, u32 slot, s32 rec, void *dest, s32 size) {
    s32 result; /* left unset as in the original: only the default of the mode switch returns it
                 * unset, and every caller passes mode 1 or 2 */
    struct SaveCopyHeader *buf;
    u8 *body;

    if (mode == 0) {
        mode = D_main_bss_80112720;
    }
    waitForSerialIdle();
    switch (mode) {
    case 1:
        osEepromLongRead(D_main_bss_801126E0, ((u32)(rec * gSaveDataBodySize + 0x20) >> 3) & 0xFF,
                         gSaveDataBuffer, gSaveDataBodySize);
        buf = gSaveDataBuffer;
        if (buf->headerChecksum != adler32(adler32(0, NULL, 0), (u8 *)buf + 8, 0x10)) {
            result = 4;
        } else {
            body = (u8 *)buf + 0x18;
            if (buf->bodyChecksum != adler32(adler32(0, NULL, 0), body, D_main_bss_801126C8)) {
                result = 4;
            } else {
                memcpy(dest, body, size);
                result = 0;
            }
        }
        break;
    case 2:
        if (slot >= 4) {
            return 0xA;
        }
        result = writeSaveDataBodyToEeprom(slot, rec, dest, size);
        break;
    }
    releaseSerialLock();
    return result;
}

void loadOrSaveAllEepromRecords(s32 mode, u32 slot, u8 *dest) {
    struct SaveCopyHeader *buf;
    u8 *hdr;
    u8 off;
    s32 i;

    if (mode == 0) {
        mode = D_main_bss_80112720;
    }
    waitForSerialIdle();
    switch (mode) {
    case 1:
        for (i = 0; i < gGamesaveAsset.data_copy_count; i++) {
            off = ((u32)(i * gSaveDataBodySize + 0x20) >> 3) & 0xFF;
            osEepromLongRead(D_main_bss_801126E0, off, gSaveDataBuffer, 0x18);
            buf = gSaveDataBuffer;
            hdr = (u8 *)buf + 8;
            if (buf->headerChecksum != adler32(adler32(0, NULL, 0), hdr, 0x10)) {
                rs_memset(dest + i * 0x10, 0, 0x10);
            } else {
                memcpy(dest + i * 0x10, hdr, 0x10);
            }
        }
        break;
    case 2:
        copySaveUnk08(slot, dest);
        break;
    }
    releaseSerialLock();
}

INCLUDE_ASM("asm/nonmatchings/main/06560", fake_func_80006BFC);
