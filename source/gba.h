// Minimal GBA hardware definitions (no library needed).
// Build with -DHOST_CHECK to type-check on a desktop compiler: registers then point at dummy memory.
#ifndef HOLDFAST_GBA_H
#define HOLDFAST_GBA_H
#include <stdint.h>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;

#ifdef HOST_CHECK
extern u8 host_io[0x400], host_pal[0x400], host_vram[0x18000], host_oam[0x400], host_sram[0x10000];
#define IO_BASE ((uintptr_t)host_io)
#define PAL_BASE ((uintptr_t)host_pal)
#define VRAM_BASE ((uintptr_t)host_vram)
#define OAM_BASE ((uintptr_t)host_oam)
#define SRAM_BASE ((uintptr_t)host_sram)
#define EWRAM_BSS
#else
#define IO_BASE 0x04000000u
#define PAL_BASE 0x05000000u
#define VRAM_BASE 0x06000000u
#define OAM_BASE 0x07000000u
#define SRAM_BASE 0x0E000000u
#define EWRAM_BSS __attribute__((section(".sbss")))
#endif

#define REG16(off) (*(volatile u16 *)(IO_BASE + (off)))
#define REG_DISPCNT   REG16(0x000)
#define REG_VCOUNT    REG16(0x006)
#define REG_BGCNT(n)  REG16(0x008 + 2 * (n))
#define REG_BGHOFS(n) REG16(0x010 + 4 * (n))
#define REG_BGVOFS(n) REG16(0x012 + 4 * (n))
#define REG_WIN0H     REG16(0x040)
#define REG_WIN0V     REG16(0x044)
#define REG_WININ     REG16(0x048)
#define REG_WINOUT    REG16(0x04A)
#define REG_BLDCNT    REG16(0x050)
#define REG_BLDALPHA  REG16(0x052)
#define REG_BLDY      REG16(0x054)
#define REG_KEYINPUT  REG16(0x130)
#define REG_WAITCNT   REG16(0x204)

#define PAL_BG   ((volatile u16 *)(PAL_BASE))
#define PAL_OBJ  ((volatile u16 *)(PAL_BASE + 0x200))
#define VRAM     ((volatile u16 *)(VRAM_BASE))
#define OAM      ((volatile u16 *)(OAM_BASE))
#define SRAM     ((volatile u8 *)(SRAM_BASE))

// DISPCNT
#define DCNT_MODE0  0x0000
#define DCNT_OBJ_1D 0x0040
#define DCNT_BG0    0x0100
#define DCNT_BG1    0x0200
#define DCNT_BG2    0x0400
#define DCNT_BG3    0x0800
#define DCNT_OBJ    0x1000
#define DCNT_WIN0   0x2000

// BGCNT
#define BG_PRIO(n) (n)
#define BG_CBB(n)  ((n) << 2)
#define BG_8BPP    0x0080
#define BG_SBB(n)  ((n) << 8)

// Charblock / screenblock addresses (u16 pointers).
#define CHARBLOCK(n)   ((volatile u16 *)(VRAM_BASE + (n) * 0x4000))
#define SCREENBLOCK(n) ((volatile u16 *)(VRAM_BASE + (n) * 0x800))
#define OBJ_TILES      ((volatile u16 *)(VRAM_BASE + 0x10000))

// Keys (KEYINPUT is active-low).
#define KEY_A      0x0001
#define KEY_B      0x0002
#define KEY_SELECT 0x0004
#define KEY_START  0x0008
#define KEY_RIGHT  0x0010
#define KEY_LEFT   0x0020
#define KEY_UP     0x0040
#define KEY_DOWN   0x0080
#define KEY_R      0x0100
#define KEY_L      0x0200

#ifdef HOST_CHECK
void host_vsync(void);   // provided by the desktop preview harness
static inline void vsync(void) { host_vsync(); }
#else
static inline void vsync(void) {
    while (REG_VCOUNT >= 160) {}
    while (REG_VCOUNT < 160) {}
}
#endif

static inline void copy16(volatile u16 *dst, const void *src, u32 bytes) {
    const u16 *s = (const u16 *)src;
    for (u32 i = 0; i < bytes / 2; i++) dst[i] = s[i];
}

#endif
