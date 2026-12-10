// THE HOLLOW - an original horror chase game for Sega Genesis (SGDK)
// Controls: D-pad move, A/B/C jump, START continue
#include <genesis.h>

#define GROUND   176
#define T_HERO   TILE_USER_INDEX
#define T_HOLLOW (T_HERO + 4)
#define T_SPIKE  (T_HOLLOW + 16)
#define T_LIGHT  (T_SPIKE + 4)
#define T_GROUND (T_LIGHT + 4)
#define JUMP     (BUTTON_A | BUTTON_B | BUTTON_C)

// Art: 16x16. '.' = clear, 1 yellow, 2 white, 3 black, 4 red, 5 purple
static const char *const heroArt[16] = {
 ".......1........","......111.......","......141.......",".......3........",
 "....22222222....","....22222222....","....23222322....","....23222322....",
 "....22222222....","....22233222....","....22222222....","....22222222....",
 "....22222222....","....22222222....",".....33..33.....","....333..333...."};
static const char *const hollowArt[16] = {
 "..5..........5..","..55...55...55..","..555555555555..",".55555555555555.",
 ".55445555554455.",".54444555544445.",".55445555554455.",".55555555555555.",
 "5525252525252555","5522222222222255","5552525252525555",".55555555555555.",
 ".55555555555555.",".55555555555555.",".55.555..555.55.",".5...5....5...5."};
static const char *const spikeArt[16] = {
 "................","................","................","................",
 "................","................","................","................",
 "...2.......2....","...2.......2....","..222.....222...","..222.....222...",
 ".22222...22222..",".22222...22222..","2222222.2222222.","2222222.2222222."};
static const char *const lightArt[16] = {
 "......3333......",".....3....3.....","....33333333....","....31111113....",
 "....31122113....","....31222213....","....31222213....","....31122113....",
 "....31111113....","....33333333....",".....333333.....","................",
 "................","................","................","................"};

static u16 nspr = 0;

static void loadArt(const char *const art[16], u16 index, u16 scale)
{
    u32 tile[8];
    u16 n = 2 * scale;
    for (u16 tx = 0; tx < n; tx++)
        for (u16 ty = 0; ty < n; ty++)
        {
            for (u16 y = 0; y < 8; y++)
            {
                u32 row = 0;
                for (u16 x = 0; x < 8; x++)
                {
                    char c = art[(ty * 8 + y) / scale][(tx * 8 + x) / scale];
                    row = (row << 4) | (c == '.' ? 0 : c - '0');
                }
                tile[y] = row;
            }
            VDP_loadTileData(tile, index++, 1, CPU);
        }
}

static void put(s16 x, s16 y, u16 size, u16 tile)
{
    VDP_setSpriteFull(nspr, x, y, SPRITE_SIZE(size, size),
                      TILE_ATTR_FULL(PAL1, 1, 0, 0, tile), nspr + 1);
    nspr++;
}

static void show(void)
{
    VDP_setSpriteLink(nspr - 1, 0);
    VDP_updateSprites(nspr, DMA);
    nspr = 0;
    SYS_doVBlankProcess();
}

static void scene(const char *a, const char *b, const char *c)
{
    PSG_setEnvelope(0, PSG_ENVELOPE_MIN);
    VDP_clearPlane(BG_A, TRUE);
    put(-32, -32, 1, T_HERO);
    show();
    VDP_drawText(a, 3, 9);
    VDP_drawText(b, 3, 12);
    VDP_drawText(c, 3, 15);
    VDP_drawText("PRESS START", 14, 22);
    while (JOY_readJoypad(JOY_1) & BUTTON_START) SYS_doVBlankProcess();
    while (!(JOY_readJoypad(JOY_1) & BUTTON_START)) SYS_doVBlankProcess();
    VDP_clearPlane(BG_A, TRUE);
}

static void drawGround(void)
{
    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL1, 0, 0, 0, T_GROUND),
                        0, GROUND / 8, 40, 28 - GROUND / 8);
}

// Player state (y and vy are in 1/16 pixel)
static s16 px, y16, vy;

static void movePlayer(s16 maxX)
{
    static u16 beep = 0;
    u16 joy = JOY_readJoypad(JOY_1);
    if ((joy & BUTTON_LEFT) && px > 0) px -= 2;
    if ((joy & BUTTON_RIGHT) && px < maxX) px += 2;
    if ((joy & JUMP) && y16 == 0)
    {
        vy = 80;
        beep = 6;
        PSG_setFrequency(0, 500);
        PSG_setEnvelope(0, PSG_ENVELOPE_MAX);
    }
    y16 += vy;
    vy -= 4;
    if (y16 <= 0) { y16 = 0; vy = 0; }
    if (beep && --beep == 0) PSG_setEnvelope(0, PSG_ENVELOPE_MIN);
}

// LEVELS: where each spike sits, in pixels from the start. Edit these!
static const u16 level1[] = {360, 560, 760, 920, 1120, 1300};
static const u16 level2[] = {360, 520, 700, 840, 1040, 1180, 1400, 1540, 1760};
static const u16 level3[] = {360, 500, 640, 820, 960, 1100, 1300, 1440, 1580, 1760, 1900, 2100};

static bool runLevel(const u16 *spikes, u16 count, u16 length, u16 speed)
{
    u16 scroll = 0, hurt = 0, frame = 0;
    char num[8];
    px = 140; y16 = 0; vy = 0;
    drawGround();
    VDP_drawText("DISTANCE LEFT:", 2, 2);

    while (scroll < length)
    {
        movePlayer(200);
        scroll += speed;
        frame++;
        if (hurt) hurt--;
        s16 py = GROUND - 16 - (y16 >> 4);

        for (u16 i = 0; i < count; i++)
        {
            s16 sx = (s16)spikes[i] - (s16)scroll;
            if (sx < -16 || sx > 320) continue;
            put(sx, GROUND - 16, 2, T_SPIKE);
            if (!hurt && (y16 >> 4) < 7 && abs(sx - px) < 11)
            {
                px -= 40;    // tripping drags you toward the Hollow
                hurt = 45;
            }
        }
        if (!(hurt & 4)) put(px, py, 2, T_HERO);
        put(0, GROUND - 36 + ((frame >> 4) & 1) * 3, 4, T_HOLLOW);
        intToStr(length - scroll, num, 4);
        VDP_drawText(num, 17, 2);
        show();
        if (px < 28) return FALSE;
    }
    return TRUE;
}

static bool finalFight(void)
{
    static const s16 spots[5] = {40, 260, 100, 280, 160};
    s16 mx = 0;
    u16 got = 0, frame = 0;
    char num[4];
    px = 220; y16 = 0; vy = 0;
    drawGround();
    VDP_drawText("LIGHTS: 0/5", 2, 2);

    while (got < 5)
    {
        movePlayer(304);
        frame++;
        // gets faster after the third light
        if (got >= 3 || (frame & 3)) mx += (px - 8 > mx) ? 1 : -1;
        s16 py = GROUND - 16 - (y16 >> 4);

        if (abs(px - spots[got]) < 14 && abs(py - (GROUND - 48)) < 16)
        {
            got++;
            intToStr(got, num, 1);
            VDP_drawText(num, 10, 2);
            if (got == 5) break;
        }
        put(px, py, 2, T_HERO);
        put(spots[got], GROUND - 48, 2, T_LIGHT);
        put(mx, GROUND - 32, 4, T_HOLLOW);
        show();
        if (abs((px + 8) - (mx + 16)) < 16 && (y16 >> 4) < 24) return FALSE;
    }
    return TRUE;
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    PAL_setColor(0, RGB24_TO_VDPCOLOR(0x000020));
    PAL_setColor(17, RGB24_TO_VDPCOLOR(0xFFCC00));
    PAL_setColor(18, RGB24_TO_VDPCOLOR(0xEEEEEE));
    PAL_setColor(19, RGB24_TO_VDPCOLOR(0x222222));
    PAL_setColor(20, RGB24_TO_VDPCOLOR(0xEE0000));
    PAL_setColor(21, RGB24_TO_VDPCOLOR(0x6622AA));
    PAL_setColor(22, RGB24_TO_VDPCOLOR(0x444444));

    loadArt(heroArt, T_HERO, 1);
    loadArt(hollowArt, T_HOLLOW, 2);
    loadArt(spikeArt, T_SPIKE, 1);
    loadArt(lightArt, T_LIGHT, 1);
    u32 ground[8] = {0x22222222, 0x66666666, 0x66366666, 0x66666666,
                     0x66666666, 0x66666366, 0x66666666, 0x66666666};
    VDP_loadTileData(ground, T_GROUND, 1, CPU);

    const u16 *levels[3] = {level1, level2, level3};
    const u16 counts[3]  = {6, 9, 12};
    const u16 lengths[3] = {1500, 1950, 2300};
    const u16 speeds[3]  = {2, 2, 3};
    const char *story[3] = {
        "THE WOODS: SOMETHING IS SMILING.",
        "THE SCHOOL: IT KNOWS YOUR NAME.",
        "THE TUNNEL: DO NOT LOOK BACK."};

    while (TRUE)
    {
        scene("          T H E   H O L L O W", "", "      DPAD MOVE   A B C JUMP");
        scene("EVERY LIGHT IN TOWN WENT OUT.", "YOU ARE WICK, THE LAST CANDLE.", "RUN.");

        for (u16 i = 0; i < 3; i++)
        {
            scene(story[i], "", "REACH THE END ALIVE.");
            while (!runLevel(levels[i], counts[i], lengths[i], speeds[i]))
                scene("IT CAUGHT YOU.", "\"LET'S PLAY AGAIN.\"", "");
        }

        scene("NOWHERE LEFT TO RUN.", "GRAB 5 LIGHTS TO BURN IT AWAY.", "JUMP OVER IT!");
        while (!finalFight())
            scene("YOUR FLAME WENT OUT.", "TRY AGAIN.", "");

        scene("THE HOLLOW SCREAMS AND FADES.", "THE TOWN LIGHTS UP AGAIN.", "THE END... ?");
    }
    return 0;
}
