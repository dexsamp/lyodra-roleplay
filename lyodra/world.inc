/*
 * LYODRA ROLEPLAY - world
 * Map spot, job, rumah, bank, dealer mobil, dan kendaraan pribadi.
 * Semua koordinat demo dan gampang di-tune di array bagian atas.
 */

#if defined _lyodra_world_included
    #endinput
#endif
#define _lyodra_world_included

// Ikon map - daftar lengkap ada di wiki SA-MP (SetPlayerMapIcon).
#define MAPICON_JOB     21
#define MAPICON_HOUSE   31

// Interior rumah (semua rumah memakai interior yang sama).
#define HOUSE_INT_X     266.0
#define HOUSE_INT_Y     305.0
#define HOUSE_INT_Z     999.15
#define HOUSE_INTERIOR  2

// ------------------------------------------------------------------ map
enum E_MAPSPOT {
    msName[32],
    Float:msX,
    Float:msY,
    Float:msZ
}

new gMapSpots[][E_MAPSPOT] = {
    {"Los Santos City Hall",   1481.1801, -1772.0381, 18.7958},
    {"All Saints Hospital",    1172.2135, -1323.5664, 15.4011},
    {"LS Police Department",   1554.7954, -1675.6403, 16.1953},
    {"Unity Station",          1743.3562, -1860.3719, 13.5745},
    {"Grove Street",           2495.0417, -1687.2198, 13.5156},
    {"Idlewood Pizza",         2094.0850, -1806.5190, 13.5547},
    {"LS Market",              2244.0171, -1666.0452, 15.3138},
    {"East Beach",             2608.3760, -1496.0284, 16.0445},
    {"Verdant Bluffs",         1306.1045, -1169.0347, 23.8281},
    {"Four Dragons Casino",    2020.0201, 1007.0295, 10.8203}
};

// ------------------------------------------------------------------ job
enum E_JOBINFO {
    jiName[24],
    jiIcon,
    Float:jiX,
    Float:jiY,
    Float:jiZ,
    jiVehModel,
    jiPay
}

new gJobs[JOB_COUNT][E_JOBINFO] = {
    {"Unemployed",      0,           0.0,     0.0,     0.0,    0,   0},
    {"Taxi Driver",     MAPICON_JOB, 1755.0,  -1876.0, 13.5,   420, 450},
    {"Bus Driver",      MAPICON_JOB, 1729.0,  -1876.0, 13.5,   431, 350},
    {"Trash Collector", MAPICON_JOB, 2244.0,  -1666.0, 15.3,   408, 300},
    {"Courier",         MAPICON_JOB, 1481.0,  -1772.0, 18.8,   482, 400}
};

new gJobPickup[JOB_COUNT];

// ------------------------------------------------------------------ rumah
enum E_HOUSE {
    hOwnerID,
    hLocked,
    hPrice,
    Float:hX,
    Float:hY,
    Float:hZ,
    hPickup
}

new gHouses[MAX_HOUSES][E_HOUSE] = {
    {0, 1, 25000,  2101.0, -1803.0, 13.5, 0},
    {0, 1, 40000,  2495.0, -1690.0, 13.5, 0},
    {0, 1, 55000,  2244.5, -1670.0, 15.3, 0},
    {0, 1, 70000,  2608.0, -1500.0, 16.0, 0},
    {0, 1, 85000,  1306.5, -1172.0, 23.8, 0},
    {0, 1, 100000, 1520.0, -1640.0, 13.5, 0},
    {0, 1, 120000, 2000.0, -1770.0, 13.5, 0},
    {0, 1, 150000, 2400.0, -1970.0, 13.5, 0}
};

// ------------------------------------------------------------------ dealer
enum E_DEALER {
    dcName[24],
    dcModel,
    dcPrice
}

new gDealerCars[][E_DEALER] = {
    {"Sultan",   560, 150000},
    {"Elegy",    562, 120000},
    {"Blista",   496, 60000},
    {"Sanchez",  468, 25000},
    {"Burrito",  482, 90000},
    {"Infernus", 411, 500000}
};

// ------------------------------------------------------------------ state
new bool:gEngine[MAX_VEHICLES];
new bool:gLocked[MAX_VEHICLES];
new gBankAction[MAX_PLAYERS];

forward OnHousesLoad();
forward OnVehicleLoad(playerid);

// ------------------------------------------------------------------ init
stock MapIcons_Show(playerid) {
    new slot = 0;
    for (new j = 1; j < JOB_COUNT; j++) {
        SetPlayerMapIcon(playerid, slot++, gJobs[j][jiX], gJobs[j][jiY], gJobs[j][jiZ],
            MAPICON_JOB, 0, MAPICON_GLOBAL);
    }
    for (new i = 0; i < MAX_HOUSES; i++) {
        SetPlayerMapIcon(playerid, slot++, gHouses[i][hX], gHouses[i][hY], gHouses[i][hZ],
            MAPICON_HOUSE, 0, MAPICON_LOCAL);
    }
    return 1;
}

// ------------------------------------------------------------------ job
stock Job_Reset(playerid) {
    if (PlayerData[playerid][pJobVehicle] != INVALID_VEHICLE_ID) {
        DestroyVehicle(PlayerData[playerid][pJobVehicle]);
        PlayerData[playerid][pJobVehicle] = INVALID_VEHICLE_ID;
    }
    PlayerData[playerid][pJob] = JOB_NONE;
    PlayerData[playerid][pJobStage] = 0;
    DisablePlayerCheckpoint(playerid);
    Hud_Update(playerid);
    return 1;
}

stock Job_NextCheckpoint(playerid) {
    new idx = random(sizeof gMapSpots);
    new stage = PlayerData[playerid][pJobStage];
    new Float:x = gMapSpots[idx][msX], Float:y = gMapSpots[idx][msY], Float:z = gMapSpots[idx][msZ];

    switch (PlayerData[playerid][pJob]) {
        case JOB_TAXI: {
            if (stage % 2 == 0) {
                format(gString, sizeof gString, "~y~Taxi~w~: jemput penumpang di ~b~%s", gMapSpots[idx][msName]);
            } else {
                format(gString, sizeof gString, "~y~Taxi~w~: antar penumpang ke ~b~%s", gMapSpots[idx][msName]);
            }
        }
        case JOB_BUS: {
            idx = stage % sizeof gMapSpots;
            x = gMapSpots[idx][msX];
            y = gMapSpots[idx][msY];
            z = gMapSpots[idx][msZ];
            format(gString, sizeof gString, "~g~Bus~w~: halte berikutnya ~b~%s", gMapSpots[idx][msName]);
        }
        case JOB_TRASH: {
            format(gString, sizeof gString, "~g~Sampah~w~: bersihkan titik di ~b~%s", gMapSpots[idx][msName]);
        }
        case JOB_COURIER: {
            if (stage % 2 == 0) {
                format(gString, sizeof gString, "~y~Kurir~w~: ambil paket di ~b~%s", gMapSpots[idx][msName]);
            } else {
                format(gString, sizeof gString, "~y~Kurir~w~: antar paket ke ~b~%s", gMapSpots[idx][msName]);
            }
        }
        default: return 0;
    }

    SetPlayerCheckpoint(playerid, x, y, z, 4.0);
    GameTextForPlayer(playerid, gString, 5000, 4);
    return 1;
}

stock Job_Start(playerid, jobid) {
    if (jobid < JOB_TAXI || jobid >= JOB_COUNT) return 0;

    Job_Reset(playerid);
    PlayerData[playerid][pJob] = jobid;
    PlayerData[playerid][pJobStage] = 0;

    new Float:x = gJobs[jobid][jiX], Float:y = gJobs[jobid][jiY], Float:z = gJobs[jobid][jiZ];
    new vid = CreateVehicle(gJobs[jobid][jiVehModel], x + 3.0, y, z, 0.0, random(126), random(126), -1);

    if (vid != INVALID_VEHICLE_ID) {
        PlayerData[playerid][pJobVehicle] = vid;
        PutPlayerInVehicle(playerid, vid, 0);
    }

    new jobname[24];
    JobName(jobid, jobname, sizeof jobname);
    format(gString, sizeof gString, "Job dimulai: %s. Ikuti checkpoint di map.", jobname);
    SendClientMessage(playerid, COLOR_GREEN, gString);
    Hud_Notify(playerid, gString);
    Hud_Update(playerid);

    Job_NextCheckpoint(playerid);
    return 1;
}

stock Job_OnCheckpoint(playerid) {
    new jobid = PlayerData[playerid][pJob];
    if (jobid == JOB_NONE) return 0;

    new pay = gJobs[jobid][jiPay];
    new bool:twoStage = (jobid == JOB_TAXI || jobid == JOB_COURIER);

    // Job dua tahap (jemput/antar) hanya dibayar saat tahap antar.
    if (twoStage && PlayerData[playerid][pJobStage] % 2 == 0) pay = 0;

    if (pay > 0) {
        AddPlayerMoney(playerid, pay);
        AddPlayerXP(playerid, 15);

        new money[24], jobname[24];
        MoneyText(pay, money, sizeof money);
        JobName(jobid, jobname, sizeof jobname);
        format(gString, sizeof gString, "+$%s (%s) | XP +15", money, jobname);
        Hud_Notify(playerid, gString);
    }

    PlayerData[playerid][pJobStage]++;

    if (PlayerData[playerid][pJobStage] >= 10) {
        SendClientMessage(playerid, COLOR_YELLOW, "Job selesai! Ambil job baru dengan /job.");
        Job_Reset(playerid);
    } else {
        Job_NextCheckpoint(playerid);
    }
    return 1;
}

// ------------------------------------------------------------------ rumah
stock House_LoadAll() {
    mysql_tquery(gDB, "SELECT id, owner_id, locked, price FROM houses", "OnHousesLoad");
    return 1;
}

public OnHousesLoad() {
    new rows = cache_num_rows();
    new id, owner, locked, price;

    for (new i = 0; i < rows; i++) {
        cache_get_value_index_int(i, 0, id);
        if (id < 1 || id > MAX_HOUSES) continue;
        cache_get_value_index_int(i, 1, owner);
        cache_get_value_index_int(i, 2, locked);
        cache_get_value_index_int(i, 3, price);

        gHouses[id - 1][hOwnerID] = owner;
        gHouses[id - 1][hLocked] = locked;
        gHouses[id - 1][hPrice] = price;
    }

    for (new i = 0; i < MAX_HOUSES; i++) {
        gHouses[i][hPickup] = CreatePickup(1273, 1, gHouses[i][hX], gHouses[i][hY], gHouses[i][hZ], -1);
    }
    return 1;
}

stock House_Nearest(playerid) {
    new found = -1;
    new Float:best = 5.0, Float:dist;

    for (new i = 0; i < MAX_HOUSES; i++) {
        dist = GetPlayerDistanceFromPoint(playerid, gHouses[i][hX], gHouses[i][hY], gHouses[i][hZ]);
        if (dist < best) {
            best = dist;
            found = i;
        }
    }
    return found;
}

stock House_Exit(playerid) {
    new id = PlayerData[playerid][pHouseID];
    if (id < 0 || id >= MAX_HOUSES) return 0;

    SetPlayerInterior(playerid, 0);
    SetPlayerPos(playerid, gHouses[id][hX], gHouses[id][hY], gHouses[id][hZ] + 1.0);
    PlayerData[playerid][pInHouse] = false;
    PlayerData[playerid][pHouseID] = -1;
    DisablePlayerCheckpoint(playerid);
    return 1;
}

// ------------------------------------------------------------------ kendaraan
stock Vehicle_LoadOwned(playerid) {
    mysql_format(gDB, gQuery, sizeof gQuery,
        "SELECT model, color1, color2 FROM vehicles WHERE owner_id = %d LIMIT 1",
        PlayerData[playerid][pDBID]);
    mysql_tquery(gDB, gQuery, "OnVehicleLoad", "d", playerid);
    return 1;
}

stock Vehicle_SpawnOwned(playerid, model, c1, c2) {
    if (PlayerData[playerid][pOwnedVehicle] != INVALID_VEHICLE_ID) {
        DestroyVehicle(PlayerData[playerid][pOwnedVehicle]);
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);

    new vid = CreateVehicle(model, x + 3.0, y + 3.0, z, 0.0, c1, c2, -1);
    if (vid == INVALID_VEHICLE_ID) return 0;

    PlayerData[playerid][pOwnedVehicle] = vid;
    gEngine[vid] = false;
    gLocked[vid] = false;
    SetVehicleParamsEx(vid, VEHICLE_PARAMS_OFF, VEHICLE_PARAMS_UNSET, VEHICLE_PARAMS_UNSET,
        VEHICLE_PARAMS_OFF, VEHICLE_PARAMS_UNSET, VEHICLE_PARAMS_UNSET, VEHICLE_PARAMS_UNSET);
    return 1;
}

public OnVehicleLoad(playerid) {
    if (!IsPlayerConnected(playerid) || !PlayerData[playerid][pLogged]) return 1;
    if (cache_num_rows() == 0) return 1;

    new model, c1, c2;
    cache_get_value_index_int(0, 0, model);
    cache_get_value_index_int(0, 1, c1);
    cache_get_value_index_int(0, 2, c2);
    Vehicle_SpawnOwned(playerid, model, c1, c2);
    return 1;
}

// ------------------------------------------------------------------ dialog
stock World_OnDialog(playerid, dialogid, response, listitem, const inputtext[]) {
    switch (dialogid) {
        case DIALOG_JOB_MENU: {
            if (!response) return 1;

            if (listitem < JOB_COUNT - 1) {
                Job_Start(playerid, listitem + 1);
            } else {
                Job_Reset(playerid);
                SendClientMessage(playerid, COLOR_GREY, "Kamu berhenti dari job.");
            }
        }
        case DIALOG_BANK_MENU: {
            if (!response) return 1;

            new money[24], bank[24];
            MoneyText(PlayerData[playerid][pMoney], money, sizeof money);
            MoneyText(PlayerData[playerid][pBank], bank, sizeof bank);

            if (listitem == 0) {
                gBankAction[playerid] = 1;
                format(gString, sizeof gString, "Uang di tangan: $%s\nMasukkan jumlah deposit:", money);
            } else if (listitem == 1) {
                gBankAction[playerid] = 2;
                format(gString, sizeof gString, "Saldo bank: $%s\nMasukkan jumlah withdraw:", bank);
            } else {
                format(gString, sizeof gString, "Uang: $%s | Bank: $%s", money, bank);
                SendClientMessage(playerid, COLOR_WHITE, gString);
                return 1;
            }
            ShowPlayerDialog(playerid, DIALOG_BANK_AMOUNT, DIALOG_STYLE_INPUT, "Bank LYODRA", gString, "Kirim", "Batal");
        }
        case DIALOG_BANK_AMOUNT: {
            if (!response) return 1;

            new amount = strval(inputtext);
            if (amount <= 0) return SendClientMessage(playerid, COLOR_RED, "Jumlah tidak valid.");

            if (gBankAction[playerid] == 1) {
                if (PlayerData[playerid][pMoney] < amount) return SendClientMessage(playerid, COLOR_RED, "Uang di tangan kurang.");
                AddPlayerMoney(playerid, -amount);
                PlayerData[playerid][pBank] += amount;
                SendClientMessage(playerid, COLOR_GREEN, "Deposit berhasil.");
            } else {
                if (PlayerData[playerid][pBank] < amount) return SendClientMessage(playerid, COLOR_RED, "Saldo bank kurang.");
                PlayerData[playerid][pBank] -= amount;
                AddPlayerMoney(playerid, amount);
                SendClientMessage(playerid, COLOR_GREEN, "Withdraw berhasil.");
            }
            Hud_Update(playerid);
        }
        case DIALOG_CAR_LIST: {
            if (!response) return 1;
            if (listitem < 0 || listitem >= sizeof gDealerCars) return 1;

            new price = gDealerCars[listitem][dcPrice];
            if (PlayerData[playerid][pMoney] < price) {
                return SendClientMessage(playerid, COLOR_RED, "Uang tidak cukup.");
            }

            new c1 = random(126), c2 = random(126);
            AddPlayerMoney(playerid, -price);
            Vehicle_SpawnOwned(playerid, gDealerCars[listitem][dcModel], c1, c2);

            mysql_format(gDB, gQuery, sizeof gQuery,
                "INSERT INTO vehicles (owner_id, model, color1, color2) VALUES (%d, %d, %d, %d)",
                PlayerData[playerid][pDBID], gDealerCars[listitem][dcModel], c1, c2);
            mysql_tquery(gDB, gQuery);

            format(gString, sizeof gString, "Kamu membeli %s.", gDealerCars[listitem][dcName]);
            SendClientMessage(playerid, COLOR_GREEN, gString);
        }
    }
    return 1;
}

// ------------------------------------------------------------------ pickup
stock World_OnPickup(playerid, pickupid) {
    for (new j = 1; j < JOB_COUNT; j++) {
        if (pickupid == gJobPickup[j]) {
            new jobname[24];
            JobName(j, jobname, sizeof jobname);
            format(gString, sizeof gString, "Job center %s - ketik /job untuk mulai", jobname);
            SendClientMessage(playerid, COLOR_YELLOW, gString);
            return 1;
        }
    }

    for (new i = 0; i < MAX_HOUSES; i++) {
        if (pickupid == gHouses[i][hPickup]) {
            new price[24];
            MoneyText(gHouses[i][hPrice], price, sizeof price);
            format(gString, sizeof gString, "Rumah #%d - /enter untuk masuk, /buyhouse untuk beli ($%s)", i + 1, price);
            SendClientMessage(playerid, COLOR_YELLOW, gString);
            return 1;
        }
    }
    return 0;
}

// ------------------------------------------------------------------ command
CMD:job(playerid, params[]) {
    #pragma unused params
    if (!PlayerData[playerid][pLogged]) return SendClientMessage(playerid, COLOR_RED, "Login dulu.");

    ShowPlayerDialog(playerid, DIALOG_JOB_MENU, DIALOG_STYLE_LIST, "Job Center LYODRA",
        "Taxi Driver\nBus Driver\nTrash Collector\nCourier\nBerhenti dari job", "Pilih", "Tutup");
    return 1;
}

CMD:bank(playerid, params[]) {
    #pragma unused params
    if (!PlayerData[playerid][pLogged]) return SendClientMessage(playerid, COLOR_RED, "Login dulu.");

    ShowPlayerDialog(playerid, DIALOG_BANK_MENU, DIALOG_STYLE_LIST, "Bank LYODRA",
        "Deposit\nWithdraw\nCek saldo", "Pilih", "Tutup");
    return 1;
}

CMD:enter(playerid, params[]) {
    #pragma unused params
    if (!PlayerData[playerid][pLogged]) return SendClientMessage(playerid, COLOR_RED, "Login dulu.");

    new id = House_Nearest(playerid);
    if (id == -1) return SendClientMessage(playerid, COLOR_GREY, "Tidak ada rumah di dekatmu.");
    if (gHouses[id][hOwnerID] != PlayerData[playerid][pDBID]) {
        return SendClientMessage(playerid, COLOR_RED, "Rumah ini bukan milikmu.");
    }

    SetPlayerInterior(playerid, HOUSE_INTERIOR);
    SetPlayerPos(playerid, HOUSE_INT_X, HOUSE_INT_Y, HOUSE_INT_Z);
    SetPlayerCheckpoint(playerid, HOUSE_INT_X - 1.0, HOUSE_INT_Y, HOUSE_INT_Z, 1.0);

    PlayerData[playerid][pInHouse] = true;
    PlayerData[playerid][pHouseID] = id;
    SendClientMessage(playerid, COLOR_YELLOW, "Masuk rumah. Keluar lewat checkpoint atau /exit.");
    return 1;
}

CMD:exit(playerid, params[]) {
    #pragma unused params
    if (!PlayerData[playerid][pInHouse]) return SendClientMessage(playerid, COLOR_GREY, "Kamu tidak di dalam rumah.");

    House_Exit(playerid);
    return 1;
}

CMD:buyhouse(playerid, params[]) {
    #pragma unused params
    if (!PlayerData[playerid][pLogged]) return SendClientMessage(playerid, COLOR_RED, "Login dulu.");

    new id = House_Nearest(playerid);
    if (id == -1) return SendClientMessage(playerid, COLOR_GREY, "Tidak ada rumah di dekatmu.");
    if (gHouses[id][hOwnerID] != 0) return SendClientMessage(playerid, COLOR_RED, "Rumah ini sudah dimiliki orang lain.");
    if (PlayerData[playerid][pMoney] < gHouses[id][hPrice]) return SendClientMessage(playerid, COLOR_RED, "Uang tidak cukup.");

    AddPlayerMoney(playerid, -gHouses[id][hPrice]);
    gHouses[id][hOwnerID] = PlayerData[playerid][pDBID];

    mysql_format(gDB, gQuery, sizeof gQuery,
        "UPDATE houses SET owner_id = %d WHERE id = %d", gHouses[id][hOwnerID], id + 1);
    mysql_tquery(gDB, gQuery);

    new price[24];
    MoneyText(gHouses[id][hPrice], price, sizeof price);
    format(gString, sizeof gString, "Kamu membeli rumah #%d seharga $%s.", id + 1, price);
    SendClientMessage(playerid, COLOR_GREEN, gString);
    return 1;
}

CMD:buycar(playerid, params[]) {
    #pragma unused params
    if (!PlayerData[playerid][pLogged]) return SendClientMessage(playerid, COLOR_RED, "Login dulu.");

    new list[512], line[64], price[24];
    list[0] = EOS;

    for (new i = 0; i < sizeof gDealerCars; i++) {
        MoneyText(gDealerCars[i][dcPrice], price, sizeof price);
        format(line, sizeof line, "%s - $%s\n", gDealerCars[i][dcName], price);
        strcat(list, line, sizeof list);
    }
    ShowPlayerDialog(playerid, DIALOG_CAR_LIST, DIALOG_STYLE_LIST, "Dealer Mobil LYODRA", list, "Beli", "Tutup");
    return 1;
}

CMD:lock(playerid, params[]) {
    #pragma unused params
    if (!IsPlayerInAnyVehicle(playerid)) return SendClientMessage(playerid, COLOR_GREY, "Kamu harus di dalam kendaraan.");

    new vid = GetPlayerVehicleID(playerid);
    if (vid != PlayerData[playerid][pOwnedVehicle]) return SendClientMessage(playerid, COLOR_RED, "Ini bukan kendaraanmu.");

    gLocked[vid] = !gLocked[vid];
    SetVehicleParamsEx(vid,
        gEngine[vid] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF,
        VEHICLE_PARAMS_UNSET,
        VEHICLE_PARAMS_UNSET,
        gLocked[vid] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF,
        VEHICLE_PARAMS_UNSET,
        VEHICLE_PARAMS_UNSET,
        VEHICLE_PARAMS_UNSET);

    if (gLocked[vid]) SendClientMessage(playerid, COLOR_YELLOW, "Kendaraan dikunci.");
    else SendClientMessage(playerid, COLOR_YELLOW, "Kendaraan dibuka.");
    return 1;
}

CMD:engine(playerid, params[]) {
    #pragma unused params
    if (!IsPlayerInAnyVehicle(playerid)) return SendClientMessage(playerid, COLOR_GREY, "Kamu harus di dalam kendaraan.");

    new vid = GetPlayerVehicleID(playerid);
    if (vid != PlayerData[playerid][pOwnedVehicle]) return SendClientMessage(playerid, COLOR_RED, "Ini bukan kendaraanmu.");

    gEngine[vid] = !gEngine[vid];
    SetVehicleParamsEx(vid,
        gEngine[vid] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF,
        VEHICLE_PARAMS_UNSET,
        VEHICLE_PARAMS_UNSET,
        gLocked[vid] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF,
        VEHICLE_PARAMS_UNSET,
        VEHICLE_PARAMS_UNSET,
        VEHICLE_PARAMS_UNSET);

    if (gEngine[vid]) SendClientMessage(playerid, COLOR_YELLOW, "Mesin dinyalakan.");
    else SendClientMessage(playerid, COLOR_YELLOW, "Mesin dimatikan.");
    return 1;
}

// ------------------------------------------------------------------ init
stock World_Init() {
    for (new j = 1; j < JOB_COUNT; j++) {
        gJobPickup[j] = CreatePickup(1239, 1, gJobs[j][jiX], gJobs[j][jiY], gJobs[j][jiZ], -1);
    }
    House_LoadAll();
    return 1;
}
