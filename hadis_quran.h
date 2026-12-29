const char hadis_000[] PROGMEM = "\"Barangsiapa bersuci di rumahnya, kemudian berjalan ke salah satu rumah Allah (masjid) untuk melaksanakan kewajiban yang Allah tetapkan, maka kedua langkahnya yang satu menghapus kesalahan dan satunya lagi meninggikan derajat,\" - ( HR. Imam Muslim )";
const char hadis_001[] PROGMEM = "\"Shalat berjamaah lebih utama 27 derajat dibanding shalat sendirian,\" - ( HR. Imam Muslim )";
const char hadis_002[] PROGMEM = "\"Kebersihan itu sebagian dari iman,\" ( HR. Muslim dan Ahmad )";
const char hadis_003[] PROGMEM = "\"Sesungguhnya Allah Ta'ala itu baik (dan) menyukai kebaikan, bersih (dan) menyukai kebersihan, mulia (dan) menyukai kemuliaan, bagus (dan) menyukai kebagusan. Oleh sebab itu, bersihkanlah lingkunganmu,\" ( HR. At- Tirmidzi )";
const char hadis_004[] PROGMEM = "\"Bahwsanya Rasulullah saw. bersabda, 'Ketika seorang laki-laki sedang berjalan di jalan, ia menemukan dahan berduri, maka ia mengambilnya (karena mengganggunya). Lalu Allah Swt. berterima kasih kepadanya dan mengampuni dosanya',\" ( HR. Bukhari )";
const char hadis_005[] PROGMEM = "\"Tuntutlah ilmu dari buaian sampai ke liang lahat,\" (Ibnu Abdil Barr).";
const char hadis_006[] PROGMEM = "\"Menuntut ilmu wajib bagi tiap muslim dan Muslimah,\" (HR. Ibnu Majah).";
const char hadis_007[] PROGMEM = "\"Sebaik-baik kalian adalah orang yang mempelajari Al-Qur'an dan mengajarkannya,\" (HR. Bukhari no. 5027).";
const char hadis_008[] PROGMEM = "\"Sesungguhnya amal itu tergantung niatnya,\" (HR. Bukhari, no. 1 dan Muslim, no. 1907).";
const char hadis_009[] PROGMEM = "\"Barang siapa tidak menyayangi, tidak akan disayangi,\" (HR Muslim).";
const char hadis_010[] PROGMEM = "\"Setiap kebaikan adalah sedekah,\" (HR Al Bukhari dan Muslim).";
const char hadis_011[] PROGMEM = "\"Shalat adalah tiang agama,\" (HR. Tirmidzi dan Ibnu Majah).";
const char hadis_012[] PROGMEM = "\"Agama adalah nasihat,\" (HR. Muslim).";
const char hadis_013[] PROGMEM = "\"Orang yang pintar membaca Al-Qur'an akan tinggal bersama Jibril,\" (HR. Bukhari Muslim).";
const char hadis_014[] PROGMEM = "\"Surga itu ada dibawah telapak kaki Ibu,\" (diriwayatkan oleh An-Nasa'i, Ibnu Majah, Ahmad, dan disahihkan oleh Al-Hakim).";
const char hadis_015[] PROGMEM = "\"Senyum engkau dihadapan saudaramu adalah sedekah,\" (HR at-Tirmidzi (no. 1956), Ibnu Hibban (no. 474 dan 529).";
const char hadis_016[] PROGMEM = "\"Sebagian dari kebaikan Islam, seseorang meninggalkan sesuatu yang tidak berguna,\" (HR. Tirmidzi).";
const char hadis_017[] PROGMEM = "\"Tidak sempurna iman seseorang, sehingga dia mencintai saudaranya seperti mencintai dirinya sendiri,\" (HR. Bukhari, no. 13 dan Muslim, no. 45).";
const char hadis_018[] PROGMEM = "\"Kebanyakan dosa anak-anak Adam itu ada pada lisannya,\" (HR ath-Thabraniy, Abu asy-Syaikh dan Ibnu Asakir).";
const char hadis_019[] PROGMEM = "\"Kita dilarang berbicara dalam sholat kecuali bacaan Al-Qur'an dan dzikir.\" (HR. Ahmad)";

const char* hadis_harian[] PROGMEM = {
  hadis_000,  hadis_001,  hadis_002,  hadis_003,  hadis_004,  hadis_005,  hadis_006,  hadis_007,
  hadis_008,  hadis_009,  hadis_010,  hadis_011,  hadis_012,  hadis_013,  hadis_014,  hadis_015,
  hadis_016,  hadis_017,  hadis_018,  hadis_019,
};

// Function to get a string from PROGMEM
void getHadisHarianToBuffer(int index, char* buffer, size_t bufferSize) {
    index = index % (sizeof(hadis_harian)/sizeof(char *));
    // Retrieve the pointer to the string from PROGMEM
    const char* strPtr = (const char*)pgm_read_dword(&(hadis_harian[index]));
    // Copy the string to the buffer
    strncpy_P(buffer, strPtr, bufferSize);
    buffer[bufferSize - 1] = '\0'; // Ensure null termination
}

const char* getHadisHarianPointer(int index) {
    index = index % (sizeof(hadis_harian)/sizeof(char *));
    return (const char*)pgm_read_dword(&(hadis_harian[index]));
}

const char quran_000[] PROGMEM = "\"Tegakkanlah sholat, tunaikanlah zakat, dan rukuklah beserta orang-orang yang rukuk. \"(Q.S Al-Baqarah: 43)";
const char quran_001[] PROGMEM = "\"Mohonlah pertolongan (kepada Allah) dengan sabar dan sholat. Sesungguhnya (sholat) itu benar-benar berat, kecuali bagi orang-orang yang khusyuk.\" (Q.S Al-Baqarah: 45)";
const char quran_002[] PROGMEM = "\"Peliharalah semua sholat (fardu) dan sholat Wustho. Berdirilah karena Allah (dalam sholat) dengan khusyu.\"  (Q.S Al-Baqarah: 238)";
const char quran_003[] PROGMEM = "\"Apabila kamu telah menyelesaikan sholat, berdzikirlah kepada Allah (mengingat dan menyebut-Nya), baik ketika kamu berdiri, duduk, maupun berbaring. Apabila kamu telah merasa aman, laksanakanlah sholat itu (dengan sempurna). Sesungguhnya sholat itu merupakan kewajiban yang waktunya telah ditentukan atas orang-orang mukmin.\" (Q.S An-Nisa:103)";
const char quran_004[] PROGMEM = "\"Dirikanlah sholat pada kedua ujung hari (pagi dan petang) dan pada bagian-bagian malam. Sesungguhnya perbuatan-perbuatan baik menghapus kesalahan-kesalahan. Itu adalah peringatan bagi orang-orang yang selalu mengingat (Allah).\" Hud:114";
const char quran_005[] PROGMEM = "\"Sungguh, Allah menyukai orang-orang yang tobat dan menyukai orang-orang yang menyucikan diri.\" - (Q.S Al-Baqarah: 222)";

const char* quran_harian[] PROGMEM = {
  quran_000,  quran_001,  quran_002,  quran_003,  quran_004,  quran_005,
};

// Function to get a string from PROGMEM
void getQuranHarianToBuffer(int index, char* buffer, size_t bufferSize) {
    index = index % (sizeof(quran_harian)/sizeof(char *));
    // Retrieve the pointer to the string from PROGMEM
    const char* strPtr = (const char*)pgm_read_dword(&(quran_harian[index]));
    // Copy the string to the buffer
    strncpy_P(buffer, strPtr, bufferSize);
    buffer[bufferSize - 1] = '\0'; // Ensure null termination
}

const char* getQuranHarianPointer(int index) {
    index = index % (sizeof(quran_harian)/sizeof(char *));
    return (const char*)pgm_read_dword(&(quran_harian[index]));
}