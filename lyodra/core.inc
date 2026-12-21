/*
 * LYODRA ROLEPLAY - core
 * Konfigurasi, data player, util, dan HUD textdraw.
 */

#if defined _lyodra_core_included
    #endinput
#endif
#define _lyodra_core_included

#include <a_samp>
#include <a_mysql>
#include <zcmd>
#include <sscanf2>

// ------------------------------------------------------------------ konfigurasi
// Database MySQL - sesuaikan dengan server kamu.
#define MYSQL_HOST          "127.0.0.1"
#define MYSQL_USER          "root"
#define MYSQL_PASSWORD      ""
#define MYSQL_DATABASE      "lyodra_rp"

#define SERVER_NAME         "LYODRA ROLEPLAY"
#define MAX_HOUSES          8

#define SPAWN_X             1481.1801
#define SPAWN_Y             -1772.0381
#define SPAWN_Z             18.7958
#define SPAWN_A             270.0
#define RESPAWN_DELAY_MS    4000

// ------------------------------------------------------------------ warna
#define COLOR_RED           0xFF1A3CFF
#define COLOR_WHITE         0xFFFFFFFF
#define COLOR_GREY          0xAFAFAFFF
#define COLOR_GREEN         0x33CC33FF
#define COLOR_YELLOW        0xFFD700FF

// ------------------------------------------------------------------ job
enum {
    JOB_NONE = 0,
    JOB_TAXI,
    JOB_BUS,
    JOB_TRASH,
    JOB_COURIER,
    JOB_COUNT
}

// ------------------------------------------------------------------ dialog
enum {
    DIALOG_LOGIN = 1000,
    DIALOG_REGISTER,
    DIALOG_JOB_MENU,
    DIALOG_BANK_MENU,
    DIALOG_BANK_AMOUNT,
    DIALOG_CAR_LIST
}

// ------------------------------------------------------------------ data player
enum E_PDATA {
    pDBID,
    pAdmin,
    pLevel,
    pXP,
    pMoney,
    pBank,
    pJob,
    pSkin,
    pJailed,
    pWanted,
    bool:pLogged,
    bool:pInHouse,
    pHouseID,
    pJobStage,
    pJobVehicle,
    pOwnedVehicle,
    pNotifyTimer
}

new PlayerData[MAX_PLAYERS][E_PDATA];
new gString[255];
new gQuery[512];
new MySQL:gDB;

// FinishLogin didefinisikan di gamemode.pwn, dipanggil dari account.inc.
forward FinishLogin(playerid);

// Timer public (dipanggil lewat SetTimer/SetTimerEx).
forward Hud_ClockTick();
forward Hud_UpdateAll();
forward Hud_HideNotify(playerid);

// ------------------------------------------------------------------ util
stock MoneyText(amount, dest[], size) {
    new digits[16], out[24];
    format(digits, sizeof digits, "%d", amount < 0 ? -amount : amount);

    new len = strlen(digits), o = 0;
    if (amount < 0) out[o++] = '-';
    for (new i = 0; i < len; i++) {
        out[o++] = digits[i];
        if ((len - i - 1) % 3 == 0 && i != len - 1) out[o++] = ',';
    }
    out[o] = EOS;
    strmid(dest, out, 0, o, size);
    return 1;
}

stock JobName(jobid, dest[], size) {
    switch (jobid) {
        case JOB_TAXI:    format(dest, size, "Taxi Driver");
        case JOB_BUS:     format(dest, size, "Bus Driver");
        case JOB_TRASH:   format(dest, size, "Trash Collector");
        case JOB_COURIER: format(dest, size, "Courier");
        default:          format(dest, size, "Unemployed");
    }
    return 1;
}

stock JobFromName(const name[]) {
    if (!strcmp(name, "Taxi Driver", true)) return JOB_TAXI;
    if (!strcmp(name, "Bus Driver", true)) return JOB_BUS;
    if (!strcmp(name, "Trash Collector", true)) return JOB_TRASH;
    if (!strcmp(name, "Courier", true)) return JOB_COURIER;
    return JOB_NONE;
}

stock XPNeed(level) {
    return level * 300;
}

// ------------------------------------------------------------------ HUD
// Warning 213 di section ini berasal dari deklarasi tag PlayerText: yang
// tidak konsisten di samp-stdlib, bukan dari logika HUD.
#pragma warning disable 213
enum E_HUD {
    HUD_PANEL,
    HUD_TITLE,
    HUD_MONEY,
    HUD_BANK,
    HUD_LEVEL,
    HUD_JOB,
    HUD_HEALTH,
    HUD_NOTIFY_BOX,
    HUD_NOTIFY
}

new PlayerText:gHud[MAX_PLAYERS][E_HUD];
new bool:gHudCreated[MAX_PLAYERS];
new Text:gTDClock;

stock Hud_Init() {
    gTDClock = TextDrawCreate(555.0, 8.0, "--:--:--");
    TextDrawFont(gTDClock, 2);
    TextDrawLetterSize(gTDClock, 0.30, 1.1);
    TextDrawColor(gTDClock, COLOR_WHITE);
    TextDrawSetOutline(gTDClock, 1);
    TextDrawSetShadow(gTDClock, 0);
    TextDrawSetProportional(gTDClock, true);
    TextDrawShowForAll(gTDClock);

    SetTimer("Hud_ClockTick", 1000, true);
    SetTimer("Hud_UpdateAll", 2000, true);
    return 1;
}

public Hud_ClockTick() {
    new h, m, s;
    gettime(h, m, s);
    format(gString, sizeof gString, "%02d:%02d:%02d", h, m, s);
    TextDrawSetString(gTDClock, gString);
    return 1;
}

stock PlayerText:HudCreateText(playerid, Float:x, Float:y, const text[], color) {
    new PlayerText:td = CreatePlayerTextDraw(playerid, x, y, text);
    PlayerTextDrawFont(playerid, td, 2);
    PlayerTextDrawLetterSize(playerid, td, 0.30, 1.0);
    PlayerTextDrawColor(playerid, td, color);
    PlayerTextDrawSetOutline(playerid, td, 1);
    PlayerTextDrawSetShadow(playerid, td, 0);
    PlayerTextDrawSetProportional(playerid, td, true);
    PlayerTextDrawBackgroundColor(playerid, td, 0x00000000);
    return td;
}

stock Hud_Create(playerid) {
    if (gHudCreated[playerid]) return 1;

    gHud[playerid][HUD_PANEL] = CreatePlayerTextDraw(playerid, 8.0, 8.0, " ");
    PlayerTextDrawFont(playerid, gHud[playerid][HUD_PANEL], 1);
    PlayerTextDrawLetterSize(playerid, gHud[playerid][HUD_PANEL], 0.30, 1.0);
    PlayerTextDrawUseBox(playerid, gHud[playerid][HUD_PANEL], true);
    PlayerTextDrawBoxColor(playerid, gHud[playerid][HUD_PANEL], 0x120005AA);
    PlayerTextDrawTextSize(playerid, gHud[playerid][HUD_PANEL], 214.0, 112.0);

    gHud[playerid][HUD_TITLE]  = HudCreateText(playerid, 14.0, 14.0, "LYODRA ROLEPLAY", COLOR_RED);
    gHud[playerid][HUD_MONEY]  = HudCreateText(playerid, 14.0, 30.0, "MONEY", COLOR_WHITE);
    gHud[playerid][HUD_BANK]   = HudCreateText(playerid, 14.0, 44.0, "BANK", COLOR_WHITE);
    gHud[playerid][HUD_LEVEL]  = HudCreateText(playerid, 14.0, 58.0, "LEVEL", COLOR_YELLOW);
    gHud[playerid][HUD_JOB]    = HudCreateText(playerid, 14.0, 72.0, "JOB", COLOR_GREEN);
    gHud[playerid][HUD_HEALTH] = HudCreateText(playerid, 14.0, 86.0, "HP", COLOR_WHITE);

    gHud[playerid][HUD_NOTIFY_BOX] = CreatePlayerTextDraw(playerid, 150.0, 360.0, " ");
    PlayerTextDrawFont(playerid, gHud[playerid][HUD_NOTIFY_BOX], 1);
    PlayerTextDrawLetterSize(playerid, gHud[playerid][HUD_NOTIFY_BOX], 0.30, 1.0);
    PlayerTextDrawUseBox(playerid, gHud[playerid][HUD_NOTIFY_BOX], true);
    PlayerTextDrawBoxColor(playerid, gHud[playerid][HUD_NOTIFY_BOX], 0x000000BB);
    PlayerTextDrawTextSize(playerid, gHud[playerid][HUD_NOTIFY_BOX], 490.0, 396.0);

    gHud[playerid][HUD_NOTIFY] = HudCreateText(playerid, 158.0, 366.0, " ", COLOR_WHITE);

    gHudCreated[playerid] = true;
    return 1;
}

stock Hud_Update(playerid) {
    if (!gHudCreated[playerid] || !PlayerData[playerid][pLogged]) return 0;

    new money[24], bank[24], jobname[24], Float:hp, Float:ap;
    MoneyText(PlayerData[playerid][pMoney], money, sizeof money);
    MoneyText(PlayerData[playerid][pBank], bank, sizeof bank);
    JobName(PlayerData[playerid][pJob], jobname, sizeof jobname);
    GetPlayerHealth(playerid, hp);
    GetPlayerArmour(playerid, ap);

    format(gString, sizeof gString, "MONEY  $%s", money);
    PlayerTextDrawSetString(playerid, gHud[playerid][HUD_MONEY], gString);

    format(gString, sizeof gString, "BANK   $%s", bank);
    PlayerTextDrawSetString(playerid, gHud[playerid][HUD_BANK], gString);

    format(gString, sizeof gString, "LEVEL  %d  XP %d/%d",
        PlayerData[playerid][pLevel], PlayerData[playerid][pXP], XPNeed(PlayerData[playerid][pLevel]));
    PlayerTextDrawSetString(playerid, gHud[playerid][HUD_LEVEL], gString);

    format(gString, sizeof gString, "JOB    %s", jobname);
    PlayerTextDrawSetString(playerid, gHud[playerid][HUD_JOB], gString);

    format(gString, sizeof gString, "HP %.0f  AP %.0f", hp, ap);
    PlayerTextDrawSetString(playerid, gHud[playerid][HUD_HEALTH], gString);
    return 1;
}

stock Hud_Show(playerid) {
    Hud_Create(playerid);

    PlayerTextDrawShow(playerid, gHud[playerid][HUD_PANEL]);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_TITLE]);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_MONEY]);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_BANK]);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_LEVEL]);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_JOB]);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_HEALTH]);

    Hud_Update(playerid);
    return 1;
}

stock Hud_Hide(playerid) {
    if (!gHudCreated[playerid]) return 0;

    PlayerTextDrawHide(playerid, gHud[playerid][HUD_PANEL]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_TITLE]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_MONEY]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_BANK]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_LEVEL]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_JOB]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_HEALTH]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_NOTIFY_BOX]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_NOTIFY]);
    return 1;
}

stock Hud_Notify(playerid, const message[]) {
    if (!gHudCreated[playerid]) return 0;

    PlayerTextDrawSetString(playerid, gHud[playerid][HUD_NOTIFY], message);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_NOTIFY_BOX]);
    PlayerTextDrawShow(playerid, gHud[playerid][HUD_NOTIFY]);

    if (PlayerData[playerid][pNotifyTimer] != 0) KillTimer(PlayerData[playerid][pNotifyTimer]);
    PlayerData[playerid][pNotifyTimer] = SetTimerEx("Hud_HideNotify", 5000, false, "d", playerid);
    return 1;
}

public Hud_HideNotify(playerid) {
    PlayerData[playerid][pNotifyTimer] = 0;
    if (!gHudCreated[playerid]) return 0;

    PlayerTextDrawHide(playerid, gHud[playerid][HUD_NOTIFY_BOX]);
    PlayerTextDrawHide(playerid, gHud[playerid][HUD_NOTIFY]);
    return 1;
}

public Hud_UpdateAll() {
    for (new i = 0, maxid = GetPlayerPoolSize(); i <= maxid; i++) {
        if (IsPlayerConnected(i) && PlayerData[i][pLogged]) Hud_Update(i);
    }
    return 1;
}
#pragma warning enable 213

// ------------------------------------------------------------------ uang & XP
stock SetPlayerMoney(playerid, amount) {
    PlayerData[playerid][pMoney] = amount;
    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, amount);
    Hud_Update(playerid);
    return 1;
}

stock AddPlayerMoney(playerid, amount) {
    return SetPlayerMoney(playerid, PlayerData[playerid][pMoney] + amount);
}

stock AddPlayerXP(playerid, amount) {
    PlayerData[playerid][pXP] += amount;

    while (PlayerData[playerid][pXP] >= XPNeed(PlayerData[playerid][pLevel])) {
        PlayerData[playerid][pXP] -= XPNeed(PlayerData[playerid][pLevel]);
        PlayerData[playerid][pLevel]++;
        SetPlayerScore(playerid, PlayerData[playerid][pLevel]);

        format(gString, sizeof gString, "Naik level! Sekarang level %d.", PlayerData[playerid][pLevel]);
        Hud_Notify(playerid, gString);
    }

    Hud_Update(playerid);
    return 1;
}

// ------------------------------------------------------------------ reset
stock ResetPlayerData(playerid) {
    PlayerData[playerid][pDBID] = 0;
    PlayerData[playerid][pAdmin] = 0;
    PlayerData[playerid][pLevel] = 1;
    PlayerData[playerid][pXP] = 0;
    PlayerData[playerid][pMoney] = 0;
    PlayerData[playerid][pBank] = 0;
    PlayerData[playerid][pJob] = JOB_NONE;
    PlayerData[playerid][pSkin] = 0;
    PlayerData[playerid][pJailed] = 0;
    PlayerData[playerid][pWanted] = 0;
    PlayerData[playerid][pLogged] = false;
    PlayerData[playerid][pInHouse] = false;
    PlayerData[playerid][pHouseID] = -1;
    PlayerData[playerid][pJobStage] = 0;
    PlayerData[playerid][pJobVehicle] = INVALID_VEHICLE_ID;
    PlayerData[playerid][pOwnedVehicle] = INVALID_VEHICLE_ID;
    PlayerData[playerid][pNotifyTimer] = 0;
}
