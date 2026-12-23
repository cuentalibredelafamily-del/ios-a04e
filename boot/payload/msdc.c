/*
 * SPDX-License-Identifier: MIT
 * MSDC0 eMMC polled-PIO transport for the A04e early payload.
 *
 * Ported from ervinnasiri-99/ios-g510 kernel/mediatek/mt6765/g510_msdc.c
 * (MIT, General Mobile GM 21 Plus), same MediaTek MT6765 MSDC0 block.
 * It reuses the eMMC that LK already trained.
 */
#include "msdc.h"

#define MSDC_CFG     0x00u
#define MSDC_INT     0x0Cu
#define MSDC_INTEN   0x10u
#define MSDC_FIFOCS  0x14u
#define MSDC_TXDATA  0x18u
#define MSDC_RXDATA  0x1Cu
#define SDC_CFG      0x30u
#define SDC_CMD      0x34u
#define SDC_ARG      0x38u
#define SDC_STS      0x3Cu
#define SDC_RESP0    0x40u
#define SDC_BLK_NUM  0x50u

#define MSDC_CFG_CKPDN  (1u << 1)
#define MSDC_CFG_PIO    (1u << 3)
#define MSDC_CFG_CKSTB  (1u << 7)
#define MSDC_FIFOCS_CLR (1u << 31)
#define MSDC_FIFOCS_RXCNT(v) ((v) & 0xFFu)
#define MSDC_FIFOCS_TXCNT(v) (((v) >> 16) & 0xFFu)

#define MSDC_INT_CMDRDY     (1u << 8)
#define MSDC_INT_CMDTMO     (1u << 9)
#define MSDC_INT_RSPCRCERR  (1u << 10)
#define MSDC_INT_XFER_COMPL (1u << 12)
#define MSDC_INT_DATTMO     (1u << 14)
#define MSDC_INT_DATCRCERR  (1u << 15)
#define MSDC_INT_ERRORS (MSDC_INT_CMDTMO | MSDC_INT_RSPCRCERR | MSDC_INT_DATTMO | MSDC_INT_DATCRCERR)

#define SDC_STS_SDCBUSY (1u << 0)
#define SDC_STS_CMDBUSY (1u << 1)
#define MSDC_RCA        (1u << 16)
#define ERROR_SPIN      2000000u

#define CMD_RSPTYP_R1   (1u << 7)
#define CMD_DTYPE_SINGLE (1u << 11)
#define CMD_DTYPE_MULTI  (2u << 11)
#define CMD_RW_WRITE    (1u << 13)
#define CMD_AUTOCMD12   (1u << 28)

static inline unsigned rd32(volatile unsigned char *b, unsigned o)
{
    return *(volatile unsigned *)(b + o);
}
static inline void wr32(volatile unsigned char *b, unsigned o, unsigned v)
{
    *(volatile unsigned *)(b + o) = v;
}

static int wait_idle(volatile unsigned char *b, unsigned mask)
{
    for (unsigned i = 0; i < ERROR_SPIN; i++)
        if ((rd32(b, SDC_STS) & mask) == 0u)
            return 0;
    return -1;
}

static int fifo_clear(volatile unsigned char *b)
{
    wr32(b, MSDC_FIFOCS, rd32(b, MSDC_FIFOCS) | MSDC_FIFOCS_CLR);
    for (unsigned i = 0; i < ERROR_SPIN; i++)
        if ((rd32(b, MSDC_FIFOCS) & MSDC_FIFOCS_CLR) == 0u)
            return 0;
    return -1;
}

static int card_status(volatile unsigned char *b, unsigned *resp)
{
    if (wait_idle(b, SDC_STS_CMDBUSY) != 0)
        return -1;
    wr32(b, MSDC_INT, rd32(b, MSDC_INT));
    wr32(b, SDC_ARG, MSDC_RCA);
    wr32(b, SDC_CMD, 13u | CMD_RSPTYP_R1);
    for (unsigned i = 0; i < ERROR_SPIN; i++) {
        unsigned st = rd32(b, MSDC_INT);
        if (st & MSDC_INT_ERRORS) { wr32(b, MSDC_INT, st); return -1; }
        if (st & MSDC_INT_CMDRDY) {
            wr32(b, MSDC_INT, MSDC_INT_CMDRDY);
            if (resp) *resp = rd32(b, SDC_RESP0);
            return 0;
        }
    }
    return -1;
}

int msdc_bring_up(volatile unsigned char *b)
{
    if (!b) return -1;
    wr32(b, MSDC_INTEN, 0u);
    wr32(b, MSDC_CFG, rd32(b, MSDC_CFG) | MSDC_CFG_CKPDN | MSDC_CFG_PIO);
    for (unsigned i = 0; i < ERROR_SPIN; i++)
        if (rd32(b, MSDC_CFG) & MSDC_CFG_CKSTB) break;
    wr32(b, MSDC_INT, rd32(b, MSDC_INT));
    if (fifo_clear(b) != 0) return -1;
    return card_status(b, 0);
}

static unsigned cmd_word(unsigned index, unsigned count, int write)
{
    if (count == 0u || count > MSDC_MAX_CHUNK_SECTORS) return 0u;
    unsigned dtype = count > 1 ? CMD_DTYPE_MULTI | CMD_AUTOCMD12 : CMD_DTYPE_SINGLE;
    return index | CMD_RSPTYP_R1 | dtype | (write ? CMD_RW_WRITE : 0u) |
           (MSDC_SECTOR_SIZE << 16);
}

static int xfer(volatile unsigned char *b, unsigned long long lba, unsigned count,
                unsigned *buf, int write)
{
    unsigned idx = write ? (count > 1 ? 25u : 24u) : (count > 1 ? 18u : 17u);
    unsigned cmd = cmd_word(idx, count, write);
    if (!b || !buf || cmd == 0u) return -1;
    if (wait_idle(b, SDC_STS_SDCBUSY | SDC_STS_CMDBUSY) != 0) return -1;
    wr32(b, MSDC_CFG, rd32(b, MSDC_CFG) | MSDC_CFG_PIO);
    if (fifo_clear(b) != 0) return -1;
    wr32(b, MSDC_INT, rd32(b, MSDC_INT));
    wr32(b, SDC_BLK_NUM, count);
    wr32(b, SDC_ARG, (unsigned)lba);
    wr32(b, SDC_CMD, cmd);

    int cmd_done = 0;
    for (unsigned i = 0; i < ERROR_SPIN; i++) {
        unsigned st = rd32(b, MSDC_INT);
        if (st & MSDC_INT_ERRORS) { wr32(b, MSDC_INT, st); return -1; }
        if (st & MSDC_INT_CMDRDY) { wr32(b, MSDC_INT, MSDC_INT_CMDRDY); cmd_done = 1; break; }
    }
    if (!cmd_done) return -1;

    unsigned words = count * (MSDC_SECTOR_SIZE / 4u);
    for (unsigned w = 0; w < words; w++) {
        unsigned spin = 0;
        if (write) {
            while (MSDC_FIFOCS_TXCNT(rd32(b, MSDC_FIFOCS)) > 124u) {
                if (rd32(b, MSDC_INT) & MSDC_INT_ERRORS) return -1;
                if (++spin > ERROR_SPIN) return -1;
            }
            wr32(b, MSDC_TXDATA, buf[w]);
        } else {
            while (MSDC_FIFOCS_RXCNT(rd32(b, MSDC_FIFOCS)) < 4u) {
                if (rd32(b, MSDC_INT) & MSDC_INT_ERRORS) return -1;
                if (++spin > ERROR_SPIN) return -1;
            }
            buf[w] = rd32(b, MSDC_RXDATA);
        }
    }
    for (unsigned i = 0; i < ERROR_SPIN; i++) {
        unsigned st = rd32(b, MSDC_INT);
        if (st & MSDC_INT_ERRORS) { wr32(b, MSDC_INT, st); return -1; }
        if (st & MSDC_INT_XFER_COMPL) { wr32(b, MSDC_INT, st); break; }
    }
    return wait_idle(b, SDC_STS_SDCBUSY);
}

int msdc_read(volatile unsigned char *b, unsigned long long lba, unsigned count,
              unsigned *dst)
{
    return xfer(b, lba, count, dst, 0);
}

int msdc_write(volatile unsigned char *b, unsigned long long lba, unsigned count,
               const unsigned *src)
{
    return xfer(b, lba, count, (unsigned *)src, 1);
}
