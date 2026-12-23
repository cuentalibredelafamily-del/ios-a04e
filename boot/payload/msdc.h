/* SPDX-License-Identifier: MIT */
#ifndef A04E_MSDC_H
#define A04E_MSDC_H

#define MSDC0_BASE 0x11230000u
#define MSDC_MAX_CHUNK_SECTORS 64u
#define MSDC_SECTOR_SIZE 512u

/* MSDC0 PIO transport, reused from ervinnasiri-99/ios-g510 (MIT). */
int msdc_bring_up(volatile unsigned char *b);
int msdc_read(volatile unsigned char *b, unsigned long long lba, unsigned count,
              unsigned *dst);
int msdc_write(volatile unsigned char *b, unsigned long long lba, unsigned count,
               const unsigned *src);

#endif
