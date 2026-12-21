/*
 * LYODRA ROLEPLAY - account
 * MySQL, autentikasi, penyimpanan data, dan command admin.
 *
 * Catatan keamanan: password di-hash oleh MySQL dengan SHA2-256.
 * Untuk server produksi besar, ganti dengan bcrypt/argon2 (plugin).
 */

#if defined _lyodra_account_included
    #endinput
#endif
#define _lyodra_account_included

stock Account_Init() {
    gDB = mysql_connect(MYSQL_HOST, MYSQL_USER, MYSQL_PASSWORD, MYSQL_DATABASE);
    if (mysql_errno(gDB) != 0) {
        print("[MYSQL] Gagal konek. Cek MYSQL_HOST/USER/PASSWORD/DATABASE di lyodra/core.inc");
        return 0;
    }
    mysql_set_charset("utf8mb4", gDB);
    print("[MYSQL] Terhubung ke database.");
    return 1;
}

// ------------------------------------------------------------------ load & save
stock Account_Load(playerid) {
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof name);

    mysql_format(gDB, gQuery, sizeof gQuery,
        "SELECT id FROM accounts WHERE username = '%e' LIMIT 1", name);
    mysql_tquery(gDB, gQuery, "OnAccountCheck", "d", playerid);
    return 1;
}

stock Account_Save(playerid) {
    if (!PlayerData[playerid][pLogged]) return 0;

    new jobname[24];
    JobName(PlayerData[playerid][pJob], jobname, sizeof jobname);

    mysql_format(gDB, gQuery, sizeof gQuery,
        "UPDATE accounts SET admin=%d, level=%d, xp=%d, money=%d, bank=%d, job='%e', skin=%d, jailed=%d, wanted=%d WHERE id=%d",
        PlayerData[playerid][pAdmin],
        PlayerData[playerid][pLevel],
        PlayerData[playerid][pXP],
        PlayerData[playerid][pMoney],
        PlayerData[playerid][pBank],
        jobname,
        PlayerData[playerid][pSkin],
        PlayerData[playerid][pJailed],
        PlayerData[playerid][pWanted],
        PlayerData[playerid][pDBID]);
    mysql_tquery(gDB, gQuery);
    return 1;
}

// ------------------------------------------------------------------ callback query
forward OnAccountCheck(playerid);
public OnAccountCheck(playerid) {
    if (!IsPlayerConnected(playerid)) return 1;

    if (cache_num_rows() > 0) {
        ShowPlayerDialog(playerid, DIALOG_LOGIN, DIALOG_STYLE_PASSWORD,
            "LYODRA ROLEPLAY - LOGIN", "Masukkan password akunmu:", "Login", "Keluar");
    } else {
        ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD,
            "LYODRA ROLEPLAY - REGISTER", "Buat password baru (minimal 4 karakter):", "Daftar", "Keluar");
    }
    return 1;
}

forward OnAccountLogin(playerid);
public OnAccountLogin(playerid) {
    if (!IsPlayerConnected(playerid)) return 1;

    if (cache_num_rows() == 0) {
        ShowPlayerDialog(playerid, DIALOG_LOGIN, DIALOG_STYLE_PASSWORD,
            "LYODRA ROLEPLAY - LOGIN", "Password salah. Coba lagi:", "Login", "Keluar");
        return 1;
    }

    new jobname[24];
    cache_get_value_index_int(0, 0, PlayerData[playerid][pDBID]);
    cache_get_value_index_int(0, 1, PlayerData[playerid][pAdmin]);
    cache_get_value_index_int(0, 2, PlayerData[playerid][pLevel]);
    cache_get_value_index_int(0, 3, PlayerData[playerid][pXP]);
    cache_get_value_index_int(0, 4, PlayerData[playerid][pMoney]);
    cache_get_value_index_int(0, 5, PlayerData[playerid][pBank]);
    cache_get_value_index(0, 6, jobname);
    cache_get_value_index_int(0, 7, PlayerData[playerid][pSkin]);
    cache_get_value_index_int(0, 8, PlayerData[playerid][pJailed]);
    cache_get_value_index_int(0, 9, PlayerData[playerid][pWanted]);

    PlayerData[playerid][pJob] = JobFromName(jobname);
    PlayerData[playerid][pLogged] = true;

    FinishLogin(playerid);
    return 1;
}

forward OnAccountRegister(playerid);
public OnAccountRegister(playerid) {
    if (!IsPlayerConnected(playerid)) return 1;

    if (cache_affected_rows() == 0) {
        ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD,
            "LYODRA ROLEPLAY - REGISTER", "Nama sudah dipakai atau database error. Coba lagi:", "Daftar", "Keluar");
        return 1;
    }

    // Ambil ulang data akun yang baru dibuat (menghindari race mysql_insert_id).
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof name);

    mysql_format(gDB, gQuery, sizeof gQuery,
        "SELECT id, admin, level, xp, money, bank, job, skin, jailed, wanted \
        FROM accounts WHERE username = '%e' LIMIT 1", name);
    mysql_tquery(gDB, gQuery, "OnAccountLogin", "d", playerid);
    return 1;
}

// ------------------------------------------------------------------ dialog auth
stock Account_OnDialog(playerid, dialogid, response, listitem, const inputtext[]) {
    #pragma unused listitem

    switch (dialogid) {
        case DIALOG_LOGIN: {
            if (!response) return Kick(playerid);

            new name[MAX_PLAYER_NAME];
            GetPlayerName(playerid, name, sizeof name);

            mysql_format(gDB, gQuery, sizeof gQuery,
                "SELECT id, admin, level, xp, money, bank, job, skin, jailed, wanted \
                FROM accounts WHERE username = '%e' AND password = SHA2('%e', 256) LIMIT 1",
                name, inputtext);
            mysql_tquery(gDB, gQuery, "OnAccountLogin", "d", playerid);
        }
        case DIALOG_REGISTER: {
            if (!response) return Kick(playerid);

            if (strlen(inputtext) < 4) {
                ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD,
                    "LYODRA ROLEPLAY - REGISTER", "Password minimal 4 karakter. Coba lagi:", "Daftar", "Keluar");
                return 1;
            }

            new name[MAX_PLAYER_NAME];
            GetPlayerName(playerid, name, sizeof name);

            mysql_format(gDB, gQuery, sizeof gQuery,
                "INSERT INTO accounts (username, password, money, level) VALUES ('%e', SHA2('%e', 256), 5000, 1)",
                name, inputtext);
            mysql_tquery(gDB, gQuery, "OnAccountRegister", "d", playerid);
        }
    }
    return 1;
}

// ------------------------------------------------------------------ player command
CMD:stats(playerid, params[]) {
    #pragma unused params
    if (!PlayerData[playerid][pLogged]) return SendClientMessage(playerid, COLOR_RED, "Login dulu.");

    new money[24], bank[24], jobname[24];
    MoneyText(PlayerData[playerid][pMoney], money, sizeof money);
    MoneyText(PlayerData[playerid][pBank], bank, sizeof bank);
    JobName(PlayerData[playerid][pJob], jobname, sizeof jobname);

    SendClientMessage(playerid, COLOR_RED, "=== STATISTIK ===");
    format(gString, sizeof gString, "Level %d (XP %d/%d) | Job: %s",
        PlayerData[playerid][pLevel], PlayerData[playerid][pXP],
        XPNeed(PlayerData[playerid][pLevel]), jobname);
    SendClientMessage(playerid, COLOR_WHITE, gString);
    format(gString, sizeof gString, "Uang: $%s | Bank: $%s", money, bank);
    SendClientMessage(playerid, COLOR_WHITE, gString);
    return 1;
}

CMD:pay(playerid, params[]) {
    if (!PlayerData[playerid][pLogged]) return SendClientMessage(playerid, COLOR_RED, "Login dulu.");

    new target, amount;
    if (sscanf(params, "dd", target, amount)) {
        return SendClientMessage(playerid, COLOR_GREY, "Usage: /pay <playerid> <jumlah>");
    }
    if (!IsPlayerConnected(target) || !PlayerData[target][pLogged]) {
        return SendClientMessage(playerid, COLOR_RED, "Player tidak ditemukan.");
    }
    if (target == playerid) return SendClientMessage(playerid, COLOR_RED, "Tidak bisa membayar diri sendiri.");
    if (amount <= 0 || PlayerData[playerid][pMoney] < amount) {
        return SendClientMessage(playerid, COLOR_RED, "Jumlah tidak valid atau uang kurang.");
    }

    AddPlayerMoney(playerid, -amount);
    AddPlayerMoney(target, amount);

    new money[24];
    MoneyText(amount, money, sizeof money);
    format(gString, sizeof gString, "Kamu mengirim $%s ke player %d.", money, target);
    SendClientMessage(playerid, COLOR_GREEN, gString);
    format(gString, sizeof gString, "Kamu menerima $%s dari player %d.", money, playerid);
    SendClientMessage(target, COLOR_GREEN, gString);
    return 1;
}

// ------------------------------------------------------------------ admin command
CMD:asetmoney(playerid, params[]) {
    if (PlayerData[playerid][pAdmin] < 2) return SendClientMessage(playerid, COLOR_RED, "Akses ditolak.");

    new target, amount;
    if (sscanf(params, "dd", target, amount)) {
        return SendClientMessage(playerid, COLOR_GREY, "Usage: /asetmoney <playerid> <jumlah>");
    }
    if (!IsPlayerConnected(target) || !PlayerData[target][pLogged]) {
        return SendClientMessage(playerid, COLOR_RED, "Player tidak ditemukan.");
    }

    SetPlayerMoney(target, amount);
    format(gString, sizeof gString, "Admin mengubah uangmu menjadi $%d.", amount);
    SendClientMessage(target, COLOR_YELLOW, gString);
    return 1;
}

CMD:asetadmin(playerid, params[]) {
    if (PlayerData[playerid][pAdmin] < 3 && !IsPlayerAdmin(playerid)) {
        return SendClientMessage(playerid, COLOR_RED, "Akses ditolak.");
    }

    new target, level;
    if (sscanf(params, "dd", target, level)) {
        return SendClientMessage(playerid, COLOR_GREY, "Usage: /asetadmin <playerid> <level 0-5>");
    }
    if (!IsPlayerConnected(target) || !PlayerData[target][pLogged]) {
        return SendClientMessage(playerid, COLOR_RED, "Player tidak ditemukan.");
    }
    if (level < 0 || level > 5) return SendClientMessage(playerid, COLOR_RED, "Level admin: 0-5.");

    PlayerData[target][pAdmin] = level;
    format(gString, sizeof gString, "Level adminmu sekarang %d.", level);
    SendClientMessage(target, COLOR_YELLOW, gString);
    return 1;
}

CMD:akick(playerid, params[]) {
    if (PlayerData[playerid][pAdmin] < 1) return SendClientMessage(playerid, COLOR_RED, "Akses ditolak.");

    new target, reason[64];
    if (sscanf(params, "ds[64]", target, reason)) {
        return SendClientMessage(playerid, COLOR_GREY, "Usage: /akick <playerid> <alasan>");
    }
    if (!IsPlayerConnected(target)) return SendClientMessage(playerid, COLOR_RED, "Player tidak ditemukan.");

    format(gString, sizeof gString, "Kamu di-kick admin. Alasan: %s", reason);
    SendClientMessage(target, COLOR_RED, gString);
    Kick(target);
    return 1;
}

CMD:aannounce(playerid, params[]) {
    if (PlayerData[playerid][pAdmin] < 2) return SendClientMessage(playerid, COLOR_RED, "Akses ditolak.");
    if (isnull(params)) return SendClientMessage(playerid, COLOR_GREY, "Usage: /aannounce <pesan>");

    format(gString, sizeof gString, "[ANNOUNCE] %s", params);
    SendClientMessageToAll(COLOR_RED, gString);
    return 1;
}
