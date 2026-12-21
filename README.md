# LYODRA ROLEPLAY

Gamemode Roleplay untuk **SA-MP 0.3.7 / open.mp**, ditulis Pawn dengan **MySQL**, HUD **textdraw**, layer **map**, job, rumah, bank, dealer mobil, dan kendaraan pribadi.

## Fitur

- **Akun MySQL** - register/login lewat dialog, password di-hash MySQL `SHA2-256`, data tersimpan otomatis saat disconnect
- **HUD textdraw** - money, bank, level/XP, job, HP/AP, jam server (player textdraw + global clock)
- **Map layer** - 10 lokasi kota (`gMapSpots`), ikon map untuk job & rumah, interior rumah, checkpoint
- **Job** - Taxi, Bus, Trash Collector, Courier: kendaraan kerja, checkpoint berantai, upah, XP, 10 tahap per sesi
- **Rumah** - 8 rumah dengan harga, beli, masuk/keluar interior, data owner di MySQL
- **Bank** - deposit / withdraw / cek saldo
- **Dealer mobil** - beli kendaraan, tersimpan di MySQL, spawn saat login
- **Kendaraan pribadi** - `/lock`, `/engine`
- **Ekonomi & progres** - level/XP, `/pay`, `/stats`
- **Admin** - `/asetmoney`, `/asetadmin`, `/akick`, `/aannounce` + akses RCON

## Struktur

```
lyodra-roleplay/
├── gamemode.pwn        entry point + callback + command umum
├── lyodra/
│   ├── core.inc        config MySQL, data player, util, HUD textdraw
│   ├── account.inc     MySQL, auth, simpan data, admin
│   └── world.inc       map, job, rumah, bank, dealer, kendaraan
├── database.sql        skema + seed rumah
├── server.cfg
├── pawn.json           manifest sampctl
└── README.md
```

## Requirement

- Server SA-MP 0.3.7 (Linux/Windows) atau open.mp
- MySQL/MariaDB
- Plugin: **MySQL** (`a_mysql`, BlueG/pBlueG **R41+**), **sscanf2**, **zcmd**
- Pawn compiler (`pawncc`) atau [sampctl](https://github.com/Southclaws/sampctl)

## 1. Setup database

```bash
mysql -u root -p < database.sql
```

Lalu sesuaikan kredensial di `lyodra/core.inc`:

```pawn
#define MYSQL_HOST      "127.0.0.1"
#define MYSQL_USER      "root"
#define MYSQL_PASSWORD  ""
#define MYSQL_DATABASE  "lyodra_rp"
```

## 2. Compile

Script build (sudah diverifikasi dengan Pawn compiler 3.10.10, hasil: 0 error / 0 warning):

```bash
./build.sh
```

atau manual:

```bash
LD_LIBRARY_PATH=tools/pawnc-3.10.10-linux/lib \
tools/pawnc-3.10.10-linux/bin/pawncc gamemode.pwn \
  -iincludes/samp-stdlib -iincludes/zcmd -iincludes/sscanf \
  -iincludes/SA-MP-MySQL -iincludes/compiler/include \
  -d3 -';+' -'(+' -ogamemodes/lyodra.amx
```

Dengan sampctl:

```bash
sampctl package ensure
sampctl package build
```

Output harus `gamemodes/lyodra.amx` karena `server.cfg` memakai `gamemode0 lyodra 1`.

Catatan:
- Toolchain (`tools/`) dan dependency (`includes/`) tidak di-commit ke repo - ambil lewat `sampctl package ensure` atau clone manual (samp-stdlib, zcmd, sscanf, SA-MP-MySQL, stdlib compiler).
- Pawn compiler rilis resmi untuk Linux masih 32-bit, jadi di Linux x86_64 butuh `libc6:i386`.
- Build terverifikasi: **0 error, 0 warning**. Warning `tag mismatch` dari deklarasi `PlayerText:` di samp-stdlib di-suppress hanya di section HUD (`core.inc`).

## 3. Menjalankan server

### Linux VPS / hosting

1. Copy server SA-MP Linux (`samp03svr`) + `gamemodes/lyodra.amx` + plugin `sscanf.so`, `mysql.so`.
2. Server SA-MP adalah binary **32-bit x86**, jadi butuh library 32-bit:
   ```bash
   sudo apt install libc6:i386 libstdc++6:i386 libmariadb3:i386
   ```
3. `chmod +x samp03svr` lalu jalankan di `screen`/`tmux`:
   ```bash
   ./samp03svr
   ```
4. Buka port **7777 TCP+UDP** di firewall.

### Windows RDP / localhost

1. Pakai `samp-server.exe`.
2. Plugin Windows: `sscanf.dll`, `mysql.dll` (folder `plugins/`), lalu `plugins sscanf mysql` di `server.cfg`.
3. MySQL bisa dari XAMPP / Laragon.
4. Izinkan port 7777 di Windows Firewall.

### Android

- **Client**: GTA San Andreas Android + SA-MP mobile client.
- **Server di Android** (opsional, untuk testing/komunitas kecil): `samp03svr` adalah binary Linux x86, jadi jalankan di **Termux + proot-distro Ubuntu + box86**, dengan MariaDB di proot yang sama. Plugin harus versi **i386 Linux**. Untuk player ramai, VPS x86 jauh lebih stabil.
- **Server di PC** lalu dimainkan dari Android lewat LAN/internet adalah setup yang paling gampang.

## 4. Admin pertama

Login RCON di client:

```
/rcon login <rcon_password>
/asetadmin <playerid> <level 0-5>
```

Level admin: `1` moderasi, `2` announce/ekonomi, `3` angkat admin lain.

## 5. Tuning map & textdraw

- **Lokasi kota**: array `gMapSpots` di `lyodra/world.inc`
- **Rumah**: array `gHouses`; harga dimuat dari tabel `houses`
- **Ikon map**: `MAPICON_JOB`, `MAPICON_HOUSE` (daftar id ikon: wiki SA-MP `SetPlayerMapIcon`)
- **Interior rumah**: `HOUSE_INT_*` di `lyodra/world.inc`
- **HUD**: posisi & warna textdraw di `lyodra/core.inc`

## Keamanan

- Password di-hash SHA2-256 oleh MySQL. Untuk produksi serius, ganti ke **bcrypt/argon2**.
- Jangan expose MySQL ke internet; buat user database khusus dengan hak terbatas.
- Rate limit dialog login dan validasi input untuk server besar.

## Catatan

- Source sudah dikompilasi dengan Pawn compiler 3.10.10: **0 error, 0 warning**, menghasilkan `gamemodes/lyodra.amx`.
- Ini kerangka RP yang solid dan jalan, bukan server RP komersial penuh. Berikutnya bisa ditambah: faction/gang, inventory, sistem kendaraan dinamis, MySQL pooling, dan anti-cheat.
