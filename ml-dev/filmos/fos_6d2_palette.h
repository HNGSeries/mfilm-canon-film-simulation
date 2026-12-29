// 使用魔灯的软件调色板。0 和 255 保持透明。
/* 魔灯在整帧转换和合成结束之后才清零请求。读取期间不能改写索引或颜色。 */
static int film_retry, film_palette_dirty, rgb_ready;
static unsigned fast_frames, slow_frames, plate_repairs;
static volatile unsigned wheel_ms;
static uint32_t rgb_cache[256];
static inline int film_busy(void)
{
    unsigned busy = __atomic_load_n(&ml_refresh_display_needed, __ATOMIC_RELAXED);
    __asm__ volatile(".arch armv7-a\n dmb ish\n .arch armv5te" ::: "memory");
    return busy != 0;
}
static void film_publish_palette(void)
{
    static uint32_t argb[256];
    if (!DISPLAY_IS_ON) return;
    for (int i=1; i<255; i++) {
        uint32_t rgb=fos_pal[i];
        if (photo_mode) {
            const uint8_t *c=i<=photo_n ? photo_pal[i-1] :
                i>=FOS_FIXED_BASE && i<FOS_FIXED_BASE+FOS_FIXED_N ? fos_fixed_rgb[i-FOS_FIXED_BASE] : 0;
            rgb=c ? ((uint32_t)(c[0]*photo_k>>8)<<16) | ((uint32_t)(c[1]*photo_k>>8)<<8) | (c[2]*photo_k>>8) : 0;
        }
        argb[i]=0xff000000u | rgb;
    }
    film_palette_dirty = 0;
    __asm__ volatile(".arch armv7-a\n dmb ish\n .arch armv5te" ::: "memory");
    rgb_ready = 0;
    film6d2_publish(argb);
}
static void palette_ours(void)
{
    if (ui_running) film_palette_dirty = 1;
    else film_publish_palette();
}
static void palette_canon(void) {rgb_ready = 0; film6d2_publish(0);}
