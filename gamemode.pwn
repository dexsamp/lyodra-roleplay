/*
 * LYODRA ROLEPLAY - entry point
 * SA-MP 0.3.7 / open.mp - MySQL - zcmd - sscanf2
 *
 * Struktur:
 *   lyodra/core.inc     konfigurasi, data player, util, HUD textdraw
 *   lyodra/account.inc  MySQL, auth, simpan data, admin
 *   lyodra/world.inc    map, job, rumah, bank, dealer, kendaraan
 */

#include "lyodra/core.inc"
#include "lyodra/account.inc"
#include "lyodra/world.inc"

forward RespawnPlayer(playerid);

// ------------------------------------------------------------------ startup
public OnGameModeInit() {
    SetGameModeText(SERVER_NAME);

    if (!Account_Init()) {
        print("[LYODRA] Database tidak terhubung. Server dihentikan.");
        SendRconCommand("exit");
        return 0;
    }

    Hud_Init();
    World_Init();

    ShowPlayerMarkers(PLAYER_MARKERS_MODE_GLOBAL);
    ShowNameTags(true);
    SetWorldTime(10);
    SetWeather(1);
    AddPlayerClass(0, SPAWN_X, SPAWN_Y, SPAWN_Z, SPAWN_A, 0, 0, 0, 0, 0, 0);

    format(gString, sizeof gString, "[LYODRA] %s siap menerima player.", SERVER_NAME);
    print(gString);
    return 1;
}

// ------------------------------------------------------------------ player lifecycle
public OnPlayerConnect(playerid) {
    ResetPlayerData(playerid);
    TogglePlayerSpectating(playerid, true);
    Account_Load(playerid);
    return 1;
}

public OnPlayerSpawn(playerid) {
    if (!PlayerData[playerid][pLogged]) {
        TogglePlayerSpectating(playerid, true);
        return 1;
    }

    SetPlayerSkin(playerid, PlayerData[playerid][pSkin]);
    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, PlayerData[playerid][pMoney]);
    SetPlayerScore(playerid, PlayerData[playerid][pLevel]);
    Hud_Show(playerid);
    return 1;
}

public OnPlayerDeath(playerid, killerid, reason) {
    #pragma unused reason

    if (killerid != INVALID_PLAYER_ID && killerid != playerid && PlayerData[killerid][pLogged]) {
        AddPlayerXP(killerid, 25);
        AddPlayerMoney(killerid, 250);

        new killerName[MAX_PLAYER_NAME], victimName[MAX_PLAYER_NAME];
        GetPlayerName(killerid, killerName, sizeof killerName);
        GetPlayerName(playerid, victimName, sizeof victimName);
        format(gString, sizeof gString, "%s membunuh %s (+25 XP, +$250)", killerName, victimName);
        SendClientMessageToAll(COLOR_YELLOW, gString);
    }

    SetTimerEx("RespawnPlayer", RESPAWN_DELAY_MS, false, "d", playerid);
    return 1;
}

public OnPlayerDisconnect(playerid, reason) {
    #pragma unused reason

    Account_Save(playerid);
    Job_Reset(playerid);

    if (PlayerData[playerid][pOwnedVehicle] != INVALID_VEHICLE_ID) {
        DestroyVehicle(PlayerData[playerid][pOwnedVehicle]);
    }
    if (PlayerData[playerid][pNotifyTimer] != 0) {
        KillTimer(PlayerData[playerid][pNotifyTimer]);
    }

    Hud_Hide(playerid);
    ResetPlayerData(playerid);
    return 1;
}

public RespawnPlayer(playerid) {
    if (!IsPlayerConnected(playerid) || !PlayerData[playerid][pLogged]) return 0;

    SetSpawnInfo(playerid, 0, PlayerData[playerid][pSkin],
        SPAWN_X, SPAWN_Y, SPAWN_Z, SPAWN_A, 0, 0, 0, 0, 0, 0);
    SpawnPlayer(playerid);
    return 1;
}

// ------------------------------------------------------------------ login selesai
public FinishLogin(playerid) {
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof name);

    TogglePlayerSpectating(playerid, false);
    SetSpawnInfo(playerid, 0, PlayerData[playerid][pSkin],
        SPAWN_X, SPAWN_Y, SPAWN_Z, SPAWN_A, 0, 0, 0, 0, 0, 0);
    SpawnPlayer(playerid);

    Hud_Show(playerid);
    MapIcons_Show(playerid);
    Vehicle_LoadOwned(playerid);

    format(gString, sizeof gString, "Selamat datang di %s, %s!", SERVER_NAME, name);
    SendClientMessage(playerid, COLOR_RED, gString);
    SendClientMessage(playerid, COLOR_GREY, "Gunakan /help untuk daftar command.");
    return 1;
}

// ------------------------------------------------------------------ interaksi dunia
public OnPlayerEnterCheckpoint(playerid) {
    if (PlayerData[playerid][pInHouse]) {
        House_Exit(playerid);
        return 1;
    }
    Job_OnCheckpoint(playerid);
    return 1;
}

public OnPlayerPickUpPickup(playerid, pickupid) {
    World_OnPickup(playerid, pickupid);
    return 1;
}

// ------------------------------------------------------------------ dialog
public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
    switch (dialogid) {
        case DIALOG_LOGIN, DIALOG_REGISTER:
            return Account_OnDialog(playerid, dialogid, response, listitem, inputtext);

        case DIALOG_JOB_MENU, DIALOG_BANK_MENU, DIALOG_BANK_AMOUNT, DIALOG_CAR_LIST:
            return World_OnDialog(playerid, dialogid, response, listitem, inputtext);
    }
    return 0;
}

// ------------------------------------------------------------------ command umum
CMD:help(playerid, params[]) {
    #pragma unused params

    SendClientMessage(playerid, COLOR_RED, "=== LYODRA ROLEPLAY ===");
    SendClientMessage(playerid, COLOR_WHITE, "/stats /bank /job /enter /exit /buyhouse /buycar /lock /engine /pay /help");
    if (PlayerData[playerid][pAdmin] > 0) {
        SendClientMessage(playerid, COLOR_RED, "Admin: /asetmoney /asetadmin /akick /aannounce");
    }
    return 1;
}
