/**
 * ============================================================================
 *  CBT-PENGAWAS APK PROJECT GENERATOR (C++17 - Zero External Dependencies)
 *  Untuk: ExamBrow Pengawas Live | SMAN 1 Tamansari
 * ============================================================================
 *
 *  FITUR YANG DIHASILKAN OTOMATIS:
 *   1. Build 1-Step di GitHub Actions (.github/workflows/build-apk.yml)
 *      -> Compile APK otomatis (Artifact + GitHub Release siap unduh).
 *   2. WebView dari pengawas.html:
 *      -> Tersimpan di internal storage aplikasi saat pertama kali dibuka
 *         (di-seed otomatis dari assets/pengawas.html bawaan APK).
 *      -> Mendukung upload manual file pengawas.html dari memori ponsel.
 *      -> Otomatis mengecek & mengunduh update pengawas.html saat terkoneksi
 *         ke server (validasi SHA-256 + ETag + signature HTML agar aman).
 *      -> Interception URL langsung pada origin server sehingga fetch /api/*,
 *         localStorage, sessionStorage, upload logo kop, dan cetak PDF
 *         Berita Acara (PrintManager) bekerja 100% normal.
 *   3. Ikon Aplikasi (ico.png), Splash Screen (splash.png), & Loading Bar
 *      real-time ke server https://server-ujian-exambrow.tail37e962.ts.net/pengawas.
 *   4. Notifikasi Ponsel, Getar Perangkat & Suara/Alarm Peringatan (Foreground + Background):
 *      -> Pelanggaran 1x atau lebih (ambang batas, ulangi/tidak, pola getar,
 *         suara/sirene/audio custom, alert siswa terkunci — semuanya bisa diatur).
 *      -> Token Ujian Baru (plus tombol aksi cepat "Salin Token" & "Hentikan Alarm").
 *      -> Ujian Akan Dimulai (waktu pengingat X menit sebelumnya bisa diatur,
 *         plus opsi notif & alarm tepat saat ujian mulai).
 *      -> Ujian Selesai (notifikasi, getar & alarm otomatis saat jam sesi berakhir
 *         atau seluruh peserta ruang selesai mengerjakan).
 *      -> Audio Custom Android per kejadian: bisa pilih Nada Bawaan Android
 *         (Ringtone/Alarm/Notifikasi) atau file audio MP3/WAV/OGG dari ponsel.
 *      -> Bonus: Notifikasi Permintaan Tukar Ruang & Sesi antar-pengawas.
 *   5. Penyimpanan Data Offline Lengkap + Auto-Sync Instan Saat Online:
 *      -> Seluruh data API (branding, dashboard live, daftar hadir, berita acara,
 *         tukar ruang) otomatis tersimpan di internal storage agar tetap terbuka saat offline.
 *      -> Perubahan / aksi saat offline masuk antrean storage & otomatis tersinkron
 *         serta memperbarui tampilan secara langsung begitu koneksi kembali online.
 *   6. Panel Pengaturan Native Lengkap (tombol gear mengambang & dari notif):
 *      -> Semua notifikasi, getar, suara/alarm custom, durasi alarm, interval polling,
 *         URL server, cache pengawas.html & data offline dapat diatur langsung di ponsel.
 *
 *  CARA COMPILE & JALANKAN:
 *    g++ -std=c++17 -O2 cbt_pengawas_apk_generator.cpp -o apk_gen
 *    ./apk_gen
 *
 *  Letakkan ico.png, splash.png, dan pengawas.html di folder yang sama
 *  sebelum menjalankan ./apk_gen agar otomatis terpasang ke dalam proyek APK.
 * ============================================================================
 */

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// ============================================================================
// 1. KONFIGURASI DEFAULT GENERATOR
// ============================================================================
struct GeneratorConfig {
    std::string outputDir = "android_project";
    std::string workflowPath = ".github/workflows/build-apk.yml";
    bool generateWorkflow = true;
    std::string appName = "CBT-Pengawas";
    std::string packageName = "id.sch.sman1tamansari.cbtpengawas";
    std::string serverUrl = "https://server-ujian-exambrow.tail37e962.ts.net/pengawas";
    std::string versionName = "1.0.0";
    int versionCode = 1;
    std::string iconPath = "ico.png";
    std::string splashPath = "splash.png";
    std::string htmlPath = "pengawas.html";
};

// ============================================================================
// 2. FUNGSI UTILITAS FILE, STRING, DAN VALIDASI PNG
// ============================================================================
std::string replaceAll(std::string text, const std::string& from, const std::string& to) {
    if (from.empty()) return text;
    std::size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.length(), to);
        pos += to.length();
    }
    return text;
}

std::string packageToPath(const std::string& pkg) {
    return replaceAll(pkg, ".", "/");
}

void ensureParentDir(const fs::path& filePath) {
    if (filePath.has_parent_path()) {
        fs::create_directories(filePath.parent_path());
    }
}

void writeTextFile(const fs::path& filePath, const std::string& content) {
    ensureParentDir(filePath);
    std::ofstream out(filePath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("Gagal menulis file: " + filePath.string());
    }
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!out.good()) {
        throw std::runtime_error("Error saat menyimpan konten ke: " + filePath.string());
    }
}

void copyBinaryFile(const fs::path& src, const fs::path& dst) {
    ensureParentDir(dst);
    std::ifstream in(src, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Gagal membaca file sumber: " + src.string());
    }
    std::ofstream out(dst, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("Gagal membuat file tujuan: " + dst.string());
    }
    out << in.rdbuf();
    if (!out.good()) {
        throw std::runtime_error("Gagal menyalin file ke: " + dst.string());
    }
}

std::string inspectPngInfo(const fs::path& filePath) {
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) return "tidak terbaca";
    in.seekg(0, std::ios::end);
    auto fileSize = static_cast<std::uintmax_t>(in.tellg());
    in.seekg(0, std::ios::beg);

    unsigned char header[24] = {};
    in.read(reinterpret_cast<char*>(header), 24);
    if (in.gcount() == 24 &&
        header[0] == 0x89 && header[1] == 0x50 && header[2] == 0x4E && header[3] == 0x47 &&
        header[4] == 0x0D && header[5] == 0x0A && header[6] == 0x1A && header[7] == 0x0A) {
        std::uint32_t w = (static_cast<std::uint32_t>(header[16]) << 24) |
                          (static_cast<std::uint32_t>(header[17]) << 16) |
                          (static_cast<std::uint32_t>(header[18]) << 8)  |
                          static_cast<std::uint32_t>(header[19]);
        std::uint32_t h = (static_cast<std::uint32_t>(header[20]) << 24) |
                          (static_cast<std::uint32_t>(header[21]) << 16) |
                          (static_cast<std::uint32_t>(header[22]) << 8)  |
                          static_cast<std::uint32_t>(header[23]);
        std::ostringstream oss;
        oss << w << "x" << h << " px, " << std::fixed << std::setprecision(1)
            << (static_cast<double>(fileSize) / 1024.0) << " KB";
        return oss.str();
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1)
        << (static_cast<double>(fileSize) / 1024.0) << " KB (bukan header PNG standar)";
    return oss.str();
}

std::string applyTokens(std::string tpl, const GeneratorConfig& cfg) {
    tpl = replaceAll(tpl, "{{APP_NAME}}", cfg.appName);
    tpl = replaceAll(tpl, "{{PACKAGE_NAME}}", cfg.packageName);
    tpl = replaceAll(tpl, "{{SERVER_URL}}", cfg.serverUrl);
    tpl = replaceAll(tpl, "{{VERSION_NAME}}", cfg.versionName);
    tpl = replaceAll(tpl, "{{VERSION_CODE}}", std::to_string(cfg.versionCode));
    return tpl;
}

// ============================================================================
// 3. TEMPLATE WORKFLOW GITHUB ACTIONS, GRADLE, PYTHON ASSET HELPER & XML
// ============================================================================

const char* TPL_GITIGNORE = R"CBTGEN(# Folder hasil generate lokal (tidak perlu di-upload ke GitHub)
android_project/
apk_gen
apk_gen.exe
*.apk
)CBTGEN";

const char* TPL_GITHUB_WORKFLOW = R"CBTGEN(name: Build APK CBT-Pengawas (1-Step)

on:
  push:
    branches: [ main, master ]
  workflow_dispatch:

permissions:
  contents: write

jobs:
  build-apk:
    name: Generate & Compile APK
    runs-on: ubuntu-latest

    steps:
      - name: Checkout repository
        uses: actions/checkout@v4

      - name: Siapkan alat (g++ & Python Pillow)
        run: |
          sudo apt-get update -qq
          sudo apt-get install -y -qq g++ python3-pil || true

      - name: Compile & jalankan Generator C++
        run: |
          g++ -std=c++17 -O2 cbt_pengawas_apk_generator.cpp -o apk_gen
          ./apk_gen --output android_project --no-workflow \
            --app-name "{{APP_NAME}}" \
            --package "{{PACKAGE_NAME}}" \
            --url "{{SERVER_URL}}" \
            --version-name "{{VERSION_NAME}}" \
            --version-code "{{VERSION_CODE}}"

      - name: Optimasi & kompresi Ikon & Splash Screen
        run: |
          cd android_project
          python3 prepare_assets.py .. || true

      - name: Setup Java 17 (Temurin)
        uses: actions/setup-java@v4
        with:
          distribution: 'temurin'
          java-version: '17'

      - name: Siapkan Android SDK 34 & Build-Tools (Native)
        run: |
          SDK_DIR="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-/usr/local/lib/android/sdk}}"
          echo "ANDROID_HOME=$SDK_DIR" >> "$GITHUB_ENV"
          echo "ANDROID_SDK_ROOT=$SDK_DIR" >> "$GITHUB_ENV"
          if [ -d "$SDK_DIR/platforms/android-34" ] && [ -d "$SDK_DIR/build-tools/34.0.0" ]; then
            echo "[OK] Android SDK 34 & Build-Tools 34.0.0 sudah terpasang di $SDK_DIR"
          else
            SDKMANAGER=$(find "$SDK_DIR/cmdline-tools" -type f -name sdkmanager 2>/dev/null | sort -V | tail -n 1)
            if [ -z "$SDKMANAGER" ]; then
              SDKMANAGER=$(command -v sdkmanager || true)
            fi
            if [ -z "$SDKMANAGER" ]; then
              echo "[ERROR] sdkmanager tidak ditemukan di $SDK_DIR"
              exit 1
            fi
            echo "[OK] Menggunakan sdkmanager: $SDKMANAGER"
            (yes || true) | "$SDKMANAGER" --sdk_root="$SDK_DIR" --licenses > /dev/null 2>&1 || true
            "$SDKMANAGER" --sdk_root="$SDK_DIR" "platforms;android-34" "build-tools;34.0.0" "platform-tools"
          fi

      - name: Setup Gradle 8.7
        uses: gradle/actions/setup-gradle@v4
        with:
          gradle-version: '8.7'

      - name: Compile APK Debug Siap Install
        working-directory: android_project
        run: |
          gradle assembleDebug --no-daemon --stacktrace
          cp app/build/outputs/apk/debug/app-debug.apk ../{{APP_NAME}}-v{{VERSION_NAME}}.apk
          ls -lh ../{{APP_NAME}}-v{{VERSION_NAME}}.apk
          sha256sum ../{{APP_NAME}}-v{{VERSION_NAME}}.apk

      - name: Upload APK sebagai Artifact
        uses: actions/upload-artifact@v4
        with:
          name: {{APP_NAME}}-APK
          path: {{APP_NAME}}-v{{VERSION_NAME}}.apk
          if-no-files-found: error

      - name: Publikasi ke GitHub Releases (siap unduh di ponsel)
        uses: softprops/action-gh-release@v2
        continue-on-error: true
        with:
          tag_name: latest
          name: "{{APP_NAME}} v{{VERSION_NAME}}"
          body: |
            APK **{{APP_NAME}}** berhasil dibangun otomatis via GitHub Actions (1-Step C++ Generator).
            - Server Target: `{{SERVER_URL}}`
            - Cache Lokal `pengawas.html` + Penyimpanan Data Offline & Auto-Sync Instan saat Online
            - Notifikasi, Getar & Alarm Custom Android untuk Pelanggaran, Token Baru, Ujian Mulai, dan Ujian Selesai
          files: {{APP_NAME}}-v{{VERSION_NAME}}.apk
)CBTGEN";

const char* TPL_PREPARE_ASSETS_PY = R"CBTGEN(#!/usr/bin/env python3
"""
Helper untuk merender multi-density launcher icon (mdpi..xxxhdpi),
adaptive icon foreground (safe-zone padding agar tidak terpotong di Android 8-15),
dan mengompresi splash.png menjadi JPEG berkualitas tinggi agar ukuran APK sangat ramping.
"""
import os
import sys

try:
    from PIL import Image, ImageDraw
except Exception as e:
    print(f"[INFO] Pillow tidak tersedia ({e}); menggunakan salinan gambar asli dari C++.")
    sys.exit(0)

repo_root = sys.argv[1] if len(sys.argv) > 1 else ".."
res_dir = os.path.join("app", "src", "main", "res")
ico_path = os.path.join(repo_root, "ico.png")
splash_path = os.path.join(repo_root, "splash.png")

def make_square_icon(src_img, size, pad_ratio=0.10, circular=False, bg=(255, 255, 255, 255)):
    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    if circular:
        mask = Image.new("L", (size, size), 0)
        draw = ImageDraw.Draw(mask)
        draw.ellipse((0, 0, size - 1, size - 1), fill=255)
        bg_layer = Image.new("RGBA", (size, size), bg)
        canvas.paste(bg_layer, (0, 0), mask)
    else:
        bg_layer = Image.new("RGBA", (size, size), bg)
        r = max(2, int(size * 0.18))
        mask = Image.new("L", (size, size), 0)
        draw = ImageDraw.Draw(mask)
        draw.rounded_rectangle((0, 0, size - 1, size - 1), radius=r, fill=255)
        canvas.paste(bg_layer, (0, 0), mask)

    inner = max(1, int(size * (1.0 - 2.0 * pad_ratio)))
    img = src_img.copy()
    img.thumbnail((inner, inner), Image.Resampling.LANCZOS)
    ox = (size - img.width) // 2
    oy = (size - img.height) // 2
    canvas.alpha_composite(img, (ox, oy))
    return canvas

if os.path.isfile(ico_path):
    try:
        src = Image.open(ico_path).convert("RGBA")
        bbox = src.getbbox()
        if bbox:
            src = src.crop(bbox)

        densities = {
            "mipmap-mdpi": 48,
            "mipmap-hdpi": 72,
            "mipmap-xhdpi": 96,
            "mipmap-xxhdpi": 144,
            "mipmap-xxxhdpi": 192,
        }
        for folder, px in densities.items():
            out_dir = os.path.join(res_dir, folder)
            os.makedirs(out_dir, exist_ok=True)
            make_square_icon(src, px, pad_ratio=0.09, circular=False).save(
                os.path.join(out_dir, "ic_launcher.png"), "PNG", optimize=True
            )
            make_square_icon(src, px, pad_ratio=0.14, circular=True).save(
                os.path.join(out_dir, "ic_launcher_round.png"), "PNG", optimize=True
            )

        nodpi_dir = os.path.join(res_dir, "drawable-nodpi")
        os.makedirs(nodpi_dir, exist_ok=True)
        fg = Image.new("RGBA", (324, 324), (0, 0, 0, 0))
        scaled = src.copy()
        scaled.thumbnail((204, 204), Image.Resampling.LANCZOS)
        fg.alpha_composite(scaled, ((324 - scaled.width) // 2, (324 - scaled.height) // 2))
        fg.save(os.path.join(nodpi_dir, "ic_launcher_fg.png"), "PNG", optimize=True)

        notif = make_square_icon(src, 192, pad_ratio=0.08, circular=False)
        notif.save(os.path.join(nodpi_dir, "app_logo.png"), "PNG", optimize=True)
        print("[OK] Ikon multi-density, adaptive foreground, dan app_logo.png selesai dioptimasi.")
    except Exception as e:
        print(f"[WARN] Gagal memproses ico.png dengan Pillow: {e}")

if os.path.isfile(splash_path):
    try:
        sp = Image.open(splash_path).convert("RGB")
        if sp.width > 1080:
            ratio = 1080.0 / sp.width
            sp = sp.resize((1080, int(sp.height * ratio)), Image.Resampling.LANCZOS)
        nodpi_dir = os.path.join(res_dir, "drawable-nodpi")
        os.makedirs(nodpi_dir, exist_ok=True)
        png_old = os.path.join(nodpi_dir, "splash_bg.png")
        if os.path.exists(png_old):
            os.remove(png_old)
        sp.save(os.path.join(nodpi_dir, "splash_bg.jpg"), "JPEG", quality=86, optimize=True)
        print("[OK] splash_bg.jpg selesai dikompresi (ukuran ramping & tetap tajam).")
    except Exception as e:
        print(f"[WARN] Gagal memproses splash.png dengan Pillow: {e}")
)CBTGEN";

const char* TPL_ROOT_BUILD_GRADLE = R"CBTGEN(plugins {
    id 'com.android.application' version '8.5.2' apply false
}
)CBTGEN";

const char* TPL_SETTINGS_GRADLE = R"CBTGEN(pluginManagement {
    repositories {
        google()
        mavenCentral()
        gradlePluginPortal()
    }
}
dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        mavenCentral()
    }
}
rootProject.name = "{{APP_NAME}}"
include ':app'
)CBTGEN";

const char* TPL_GRADLE_PROPERTIES = R"CBTGEN(org.gradle.jvmargs=-Xmx2048m -Dfile.encoding=UTF-8
android.useAndroidX=false
android.nonTransitiveRClass=true
)CBTGEN";

const char* TPL_APP_BUILD_GRADLE = R"CBTGEN(plugins {
    id 'com.android.application'
}

android {
    namespace '{{PACKAGE_NAME}}'
    compileSdk 34

    defaultConfig {
        applicationId "{{PACKAGE_NAME}}"
        minSdk 24
        targetSdk 34
        versionCode {{VERSION_CODE}}
        versionName "{{VERSION_NAME}}"
    }

    buildTypes {
        debug {
            minifyEnabled false
        }
        release {
            minifyEnabled false
        }
    }

    compileOptions {
        sourceCompatibility JavaVersion.VERSION_17
        targetCompatibility JavaVersion.VERSION_17
    }
}
)CBTGEN";

const char* TPL_ANDROID_MANIFEST = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android">

    <uses-permission android:name="android.permission.INTERNET" />
    <uses-permission android:name="android.permission.ACCESS_NETWORK_STATE" />
    <uses-permission android:name="android.permission.VIBRATE" />
    <uses-permission android:name="android.permission.POST_NOTIFICATIONS" />
    <uses-permission android:name="android.permission.FOREGROUND_SERVICE" />
    <uses-permission android:name="android.permission.FOREGROUND_SERVICE_DATA_SYNC" />
    <uses-permission android:name="android.permission.WAKE_LOCK" />
    <uses-permission android:name="android.permission.RECEIVE_BOOT_COMPLETED" />

    <application
        android:allowBackup="true"
        android:icon="@mipmap/ic_launcher"
        android:roundIcon="@mipmap/ic_launcher_round"
        android:label="@string/app_name"
        android:networkSecurityConfig="@xml/network_security_config"
        android:supportsRtl="true"
        android:theme="@style/AppTheme"
        android:usesCleartextTraffic="true">

        <activity
            android:name=".MainActivity"
            android:configChanges="orientation|screenSize|keyboardHidden|smallestScreenSize|screenLayout"
            android:exported="true"
            android:launchMode="singleTop"
            android:windowSoftInputMode="adjustResize">
            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
            </intent-filter>
        </activity>

        <service
            android:name=".ProctorMonitorService"
            android:enabled="true"
            android:exported="false"
            android:foregroundServiceType="dataSync" />

        <receiver
            android:name=".NotificationActionReceiver"
            android:exported="false" />

        <receiver
            android:name=".BootReceiver"
            android:enabled="true"
            android:exported="true">
            <intent-filter>
                <action android:name="android.intent.action.BOOT_COMPLETED" />
            </intent-filter>
        </receiver>

    </application>
</manifest>
)CBTGEN";

const char* TPL_STRINGS_XML = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<resources>
    <string name="app_name">{{APP_NAME}}</string>
</resources>
)CBTGEN";

const char* TPL_COLORS_XML = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<resources>
    <color name="cbt_orange_primary">#EA580C</color>
    <color name="cbt_orange_dark">#C2410C</color>
    <color name="cbt_orange_light">#FB923C</color>
    <color name="cbt_amber_accent">#FACC15</color>
    <color name="cbt_bg_white">#FFFFFF</color>
    <color name="cbt_text_dark">#0F172A</color>
    <color name="cbt_text_muted">#64748B</color>
</resources>
)CBTGEN";

const char* TPL_STYLES_XML = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<resources>
    <style name="AppTheme" parent="android:Theme.DeviceDefault.Light.NoActionBar">
        <item name="android:windowBackground">@drawable/splash_window_bg</item>
        <item name="android:statusBarColor">#E04A00</item>
        <item name="android:navigationBarColor">#C2410C</item>
        <item name="android:windowLightStatusBar">false</item>
    </style>
</resources>
)CBTGEN";

const char* TPL_BG_ORANGE_GRADIENT = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<shape xmlns:android="http://schemas.android.com/apk/res/android" android:shape="rectangle">
    <gradient
        android:angle="270"
        android:startColor="#FF7A00"
        android:centerColor="#F25C05"
        android:endColor="#C83E00" />
</shape>
)CBTGEN";

const char* TPL_SPLASH_WINDOW_BG = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<layer-list xmlns:android="http://schemas.android.com/apk/res/android">
    <item android:drawable="@drawable/bg_orange_gradient" />
</layer-list>
)CBTGEN";

const char* TPL_PROGRESS_SPLASH = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<layer-list xmlns:android="http://schemas.android.com/apk/res/android">
    <item android:id="@android:id/background">
        <shape android:shape="rectangle">
            <corners android:radius="99dp" />
            <solid android:color="#40FFFFFF" />
        </shape>
    </item>
    <item android:id="@android:id/progress">
        <clip>
            <shape android:shape="rectangle">
                <corners android:radius="99dp" />
                <gradient
                    android:angle="0"
                    android:startColor="#FEF08A"
                    android:endColor="#FACC15" />
            </shape>
        </clip>
    </item>
</layer-list>
)CBTGEN";

const char* TPL_IC_STAT_CBT = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<vector xmlns:android="http://schemas.android.com/apk/res/android"
    android:width="24dp"
    android:height="24dp"
    android:viewportWidth="24"
    android:viewportHeight="24">
    <path
        android:fillColor="#FFFFFF"
        android:pathData="M12,2L4,5v6.09c0,5.05 3.41,9.76 8,10.91c4.59,-1.15 8,-5.86 8,-10.91V5L12,2zM10.9,15.5L7.4,12l1.4,-1.4l2.1,2.1l4.9,-4.9l1.4,1.4L10.9,15.5z" />
</vector>
)CBTGEN";

const char* TPL_IC_GEAR = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<vector xmlns:android="http://schemas.android.com/apk/res/android"
    android:width="24dp"
    android:height="24dp"
    android:viewportWidth="24"
    android:viewportHeight="24">
    <path
        android:fillColor="#FFFFFF"
        android:pathData="M19.14,12.94c0.04,-0.3 0.06,-0.61 0.06,-0.94c0,-0.32 -0.02,-0.64 -0.07,-0.94l2.03,-1.58c0.18,-0.14 0.23,-0.41 0.12,-0.61l-1.92,-3.32c-0.12,-0.22 -0.37,-0.29 -0.59,-0.22l-2.39,0.96c-0.5,-0.38 -1.03,-0.7 -1.62,-0.94L14.4,2.81c-0.04,-0.24 -0.24,-0.41 -0.48,-0.41h-3.84c-0.24,0 -0.43,0.17 -0.47,0.41L9.25,5.35C8.66,5.59 8.12,5.92 7.63,6.29L5.24,5.33c-0.22,-0.08 -0.47,0 -0.59,0.22L2.74,8.87C2.62,9.08 2.66,9.34 2.86,9.48l2.03,1.58C4.84,11.36 4.8,11.69 4.8,12s0.02,0.64 0.07,0.94l-2.03,1.58c-0.18,0.14 -0.23,0.41 -0.12,0.61l1.92,3.32c0.12,0.22 0.37,0.29 0.59,0.22l2.39,-0.96c0.5,0.38 1.03,0.7 1.62,0.94l0.36,2.54c0.05,0.24 0.24,0.41 0.48,0.41h3.84c0.24,0 0.44,-0.17 0.47,-0.41l0.36,-2.54c0.59,-0.24 1.13,-0.56 1.62,-0.94l2.39,0.96c0.22,0.08 0.47,0 0.59,-0.22l1.92,-3.32c0.12,-0.22 0.07,-0.47 -0.12,-0.61L19.14,12.94zM12,15.6c-1.98,0 -3.6,-1.62 -3.6,-3.6s1.62,-3.6 3.6,-3.6s3.6,1.62 3.6,3.6S13.98,15.6 12,15.6z" />
</vector>
)CBTGEN";

const char* TPL_ADAPTIVE_ICON = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@color/cbt_bg_white" />
    <foreground android:drawable="@drawable/ic_launcher_fg" />
</adaptive-icon>
)CBTGEN";

const char* TPL_NETWORK_SECURITY_CONFIG = R"CBTGEN(<?xml version="1.0" encoding="utf-8"?>
<network-security-config>
    <base-config cleartextTrafficPermitted="true">
        <trust-anchors>
            <certificates src="system" />
            <certificates src="user" />
        </trust-anchors>
    </base-config>
</network-security-config>
)CBTGEN";

const char* TPL_FALLBACK_HTML = R"CBTGEN(<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>{{APP_NAME}} - Menunggu Koneksi</title>
<style>
  body { margin:0; font-family:sans-serif; min-height:100vh; display:flex; align-items:center; justify-content:center;
         background:linear-gradient(135deg,#fff7ed,#ffedd5); color:#0f172a; padding:20px; box-sizing:border-box; }
  .card { background:#fff; border-radius:20px; padding:28px; max-width:400px; text-align:center;
          box-shadow:0 16px 40px rgba(234,88,12,0.18); border:1px solid #fed7aa; }
  h1 { color:#ea580c; font-size:22px; margin:0 0 10px; }
  p { color:#475569; font-size:14px; line-height:1.5; margin:0 0 18px; }
  button { background:#ea580c; color:#fff; border:none; padding:12px 20px; border-radius:12px;
           font-weight:700; font-size:14px; cursor:pointer; }
</style>
</head>
<body>
  <div class="card">
    <h1>{{APP_NAME}}</h1>
    <p>File <strong>pengawas.html</strong> bawaan belum disertakan saat build. Aplikasi akan otomatis mengunduh dari server begitu perangkat terhubung.</p>
    <button onclick="location.reload()">Coba Muat Ulang</button>
  </div>
</body>
</html>
)CBTGEN";

// ============================================================================
// 4. SUMBER KODE JAVA ANDROID (MANDIRI, TANPA DEPENDENSI BERAT)
// ============================================================================

const char* TPL_APP_CONFIG_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.net.Uri;

/**
 * Konfigurasi global yang diinjeksi otomatis oleh Generator C++.
 */
public final class AppConfig {
    public static final String APP_NAME = "{{APP_NAME}}";
    public static final String DEFAULT_SERVER_URL = "{{SERVER_URL}}";
    public static final String VERSION_NAME = "{{VERSION_NAME}}";
    public static final int VERSION_CODE = {{VERSION_CODE}};

    public static final String CACHE_DIR_NAME = "web_cache";
    public static final String CACHE_FILE_NAME = "pengawas.html";
    public static final String CACHE_TEMP_NAME = "pengawas.html.tmp";

    public static final String CHANNEL_VIOLATION = "cbt_violation_v2";
    public static final String CHANNEL_TOKEN = "cbt_token_v2";
    public static final String CHANNEL_EXAM_START = "cbt_exam_start_v2";
    public static final String CHANNEL_EXAM_END = "cbt_exam_end_v2";
    public static final String CHANNEL_SWAP = "cbt_swap_v2";
    public static final String CHANNEL_SERVICE = "cbt_service_v1";

    public static final String EVENT_VIOLATION = "violation";
    public static final String EVENT_TOKEN = "token";
    public static final String EVENT_EXAM_START = "exam_start";
    public static final String EVENT_EXAM_END = "exam_end";

    public static final int NOTIF_SERVICE_ID = 1001;
    public static final int NOTIF_TOKEN_ID = 2001;
    public static final int NOTIF_UPDATE_ID = 2002;
    public static final int NOTIF_SWAP_ID = 2003;
    public static final int NOTIF_SYNC_ID = 2004;

    public static final String ACTION_COPY_TOKEN = "{{PACKAGE_NAME}}.ACTION_COPY_TOKEN";
    public static final String ACTION_STOP_ALARM = "{{PACKAGE_NAME}}.ACTION_STOP_ALARM";
    public static final String ACTION_RELOAD_SETTINGS = "{{PACKAGE_NAME}}.ACTION_RELOAD_SETTINGS";
    public static final String ACTION_SESSION_EXPIRED = "{{PACKAGE_NAME}}.ACTION_SESSION_EXPIRED";
    public static final String EXTRA_TOKEN_VALUE = "token_value";
    public static final String EXTRA_OPEN_SETTINGS = "open_settings";
    public static final String EXTRA_STOP_ALARM = "stop_alarm";

    private AppConfig() {}

    /** Ambil origin scheme://host(:port) dari URL server. */
    public static String extractOrigin(String serverUrl) {
        try {
            Uri uri = Uri.parse(serverUrl != null ? serverUrl.trim() : DEFAULT_SERVER_URL);
            String scheme = uri.getScheme() != null ? uri.getScheme() : "https";
            String authority = uri.getAuthority();
            if (authority == null || authority.isEmpty()) {
                return "https://server-ujian-exambrow.tail37e962.ts.net";
            }
            return scheme + "://" + authority;
        } catch (Exception e) {
            return "https://server-ujian-exambrow.tail37e962.ts.net";
        }
    }

    /** Bentuk URL API penuh berdasarkan origin server aktif. */
    public static String apiUrl(String serverUrl, String apiPath) {
        String origin = extractOrigin(serverUrl);
        if (apiPath.startsWith("/")) {
            return origin + apiPath;
        }
        return origin + "/" + apiPath;
    }

    /**
     * Cek apakah request WebView adalah halaman utama pengawas.html
     * agar dilayani dari penyimpanan lokal (storage).
     */
    public static boolean isTargetPageRequest(String reqUrl, String serverUrl) {
        if (reqUrl == null || reqUrl.isEmpty()) return false;
        try {
            Uri req = Uri.parse(reqUrl);
            Uri tgt = Uri.parse(serverUrl != null ? serverUrl.trim() : DEFAULT_SERVER_URL);
            if (req.getHost() == null || tgt.getHost() == null) return false;
            if (!req.getHost().equalsIgnoreCase(tgt.getHost())) return false;

            String reqPath = req.getPath() != null ? req.getPath() : "/";
            String tgtPath = tgt.getPath() != null ? tgt.getPath() : "/pengawas";
            if (reqPath.endsWith("/") && reqPath.length() > 1) {
                reqPath = reqPath.substring(0, reqPath.length() - 1);
            }
            if (tgtPath.endsWith("/") && tgtPath.length() > 1) {
                tgtPath = tgtPath.substring(0, tgtPath.length() - 1);
            }
            return reqPath.equalsIgnoreCase(tgtPath)
                    || reqPath.equalsIgnoreCase("/pengawas")
                    || reqPath.equalsIgnoreCase("/pengawas.html");
        } catch (Exception e) {
            return false;
        }
    }
}
)CBTGEN";

const char* TPL_PREFS_MANAGER_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.content.Context;
import android.content.SharedPreferences;

/**
 * Penyimpanan seluruh pengaturan notifikasi, getar, cache HTML,
 * sesi login pengawas, dan state dedup notifikasi.
 */
public class PrefsManager {
    private static final String PREF_NAME = "cbt_pengawas_prefs";
    private final SharedPreferences sp;

    public PrefsManager(Context ctx) {
        this.sp = ctx.getApplicationContext().getSharedPreferences(PREF_NAME, Context.MODE_PRIVATE);
    }

    // ---- Server & Cache ----
    public String getServerUrl() {
        String val = sp.getString("server_url", AppConfig.DEFAULT_SERVER_URL);
        return (val == null || val.trim().isEmpty()) ? AppConfig.DEFAULT_SERVER_URL : val.trim();
    }
    public void setServerUrl(String url) { sp.edit().putString("server_url", url.trim()).apply(); }

    public boolean isAutoUpdateHtml() { return sp.getBoolean("auto_update_html", true); }
    public void setAutoUpdateHtml(boolean v) { sp.edit().putBoolean("auto_update_html", v).apply(); }

    public String getCachedHtmlHash() { return sp.getString("cached_html_hash", ""); }
    public void setCachedHtmlHash(String v) { sp.edit().putString("cached_html_hash", v).apply(); }

    public String getCachedHtmlEtag() { return sp.getString("cached_html_etag", ""); }
    public void setCachedHtmlEtag(String v) { sp.edit().putString("cached_html_etag", v).apply(); }

    public String getCachedHtmlLastMod() { return sp.getString("cached_html_lastmod", ""); }
    public void setCachedHtmlLastMod(String v) { sp.edit().putString("cached_html_lastmod", v).apply(); }

    public String getCachedHtmlUpdatedAt() { return sp.getString("cached_html_updated_at", "-"); }
    public void setCachedHtmlUpdatedAt(String v) { sp.edit().putString("cached_html_updated_at", v).apply(); }

    public String getCachedHtmlSource() { return sp.getString("cached_html_source", "assets"); }
    public void setCachedHtmlSource(String v) { sp.edit().putString("cached_html_source", v).apply(); }

    public int getCachedBundledVersion() { return sp.getInt("cached_bundled_version", 0); }
    public void setCachedBundledVersion(int v) { sp.edit().putInt("cached_bundled_version", v).apply(); }

    // ---- Monitoring Latar Belakang ----
    public boolean isBgServiceEnabled() { return sp.getBoolean("bg_service_enabled", true); }
    public void setBgServiceEnabled(boolean v) { sp.edit().putBoolean("bg_service_enabled", v).apply(); }

    public int getPollIntervalSec() { return Math.max(3, Math.min(60, sp.getInt("poll_interval_sec", 5))); }
    public void setPollIntervalSec(int sec) { sp.edit().putInt("poll_interval_sec", Math.max(3, Math.min(60, sec))).apply(); }

    public boolean isNotifSoundEnabled() { return sp.getBoolean("notif_sound_enabled", true); }
    public void setNotifSoundEnabled(boolean v) { sp.edit().putBoolean("notif_sound_enabled", v).apply(); }

    public boolean isAlarmUseAlarmStream() { return sp.getBoolean("alarm_use_alarm_stream", true); }
    public void setAlarmUseAlarmStream(boolean v) { sp.edit().putBoolean("alarm_use_alarm_stream", v).apply(); }

    public int getAlarmDurationSec() { return Math.max(2, Math.min(30, sp.getInt("alarm_duration_sec", 5))); }
    public void setAlarmDurationSec(int sec) { sp.edit().putInt("alarm_duration_sec", Math.max(2, Math.min(30, sec))).apply(); }

    public boolean isShowFloatingSettingsBtn() { return sp.getBoolean("show_floating_btn", true); }
    public void setShowFloatingSettingsBtn(boolean v) { sp.edit().putBoolean("show_floating_btn", v).apply(); }

    // ---- Notifikasi Pelanggaran ----
    public boolean isNotifViolationEnabled() { return sp.getBoolean("notif_violation", true); }
    public void setNotifViolationEnabled(boolean v) { sp.edit().putBoolean("notif_violation", v).apply(); }

    public boolean isVibrateViolationEnabled() { return sp.getBoolean("vibrate_violation", true); }
    public void setVibrateViolationEnabled(boolean v) { sp.edit().putBoolean("vibrate_violation", v).apply(); }

    public boolean isSoundViolationEnabled() { return sp.getBoolean("sound_violation", true); }
    public void setSoundViolationEnabled(boolean v) { sp.edit().putBoolean("sound_violation", v).apply(); }

    public int getViolationSoundType() { return sp.getInt("violation_sound_type", 2); }
    public void setViolationSoundType(int v) { sp.edit().putInt("violation_sound_type", v).apply(); }

    public int getViolationThreshold() { return Math.max(1, Math.min(10, sp.getInt("violation_threshold", 1))); }
    public void setViolationThreshold(int v) { sp.edit().putInt("violation_threshold", Math.max(1, Math.min(10, v))).apply(); }

    public boolean isRepeatOnViolationIncrease() { return sp.getBoolean("repeat_violation_inc", true); }
    public void setRepeatOnViolationIncrease(boolean v) { sp.edit().putBoolean("repeat_violation_inc", v).apply(); }

    public boolean isNotifSuspendedEnabled() { return sp.getBoolean("notif_suspended", true); }
    public void setNotifSuspendedEnabled(boolean v) { sp.edit().putBoolean("notif_suspended", v).apply(); }

    public boolean isAlertExistingOnLogin() { return sp.getBoolean("alert_existing_login", true); }
    public void setAlertExistingOnLogin(boolean v) { sp.edit().putBoolean("alert_existing_login", v).apply(); }

    public int getViolationVibratePattern() { return sp.getInt("violation_vib_pat", 2); }
    public void setViolationVibratePattern(int v) { sp.edit().putInt("violation_vib_pat", v).apply(); }

    // ---- Notifikasi Token Baru ----
    public boolean isNotifTokenEnabled() { return sp.getBoolean("notif_token", true); }
    public void setNotifTokenEnabled(boolean v) { sp.edit().putBoolean("notif_token", v).apply(); }

    public boolean isVibrateTokenEnabled() { return sp.getBoolean("vibrate_token", true); }
    public void setVibrateTokenEnabled(boolean v) { sp.edit().putBoolean("vibrate_token", v).apply(); }

    public boolean isSoundTokenEnabled() { return sp.getBoolean("sound_token", true); }
    public void setSoundTokenEnabled(boolean v) { sp.edit().putBoolean("sound_token", v).apply(); }

    public int getTokenSoundType() { return sp.getInt("token_sound_type", 3); }
    public void setTokenSoundType(int v) { sp.edit().putInt("token_sound_type", v).apply(); }

    public int getTokenVibratePattern() { return sp.getInt("token_vib_pat", 1); }
    public void setTokenVibratePattern(int v) { sp.edit().putInt("token_vib_pat", v).apply(); }

    // ---- Notifikasi Ujian Akan Mulai ----
    public boolean isNotifExamStartEnabled() { return sp.getBoolean("notif_exam_start", true); }
    public void setNotifExamStartEnabled(boolean v) { sp.edit().putBoolean("notif_exam_start", v).apply(); }

    public boolean isVibrateExamStartEnabled() { return sp.getBoolean("vibrate_exam_start", true); }
    public void setVibrateExamStartEnabled(boolean v) { sp.edit().putBoolean("vibrate_exam_start", v).apply(); }

    public boolean isSoundExamStartEnabled() { return sp.getBoolean("sound_exam_start", true); }
    public void setSoundExamStartEnabled(boolean v) { sp.edit().putBoolean("sound_exam_start", v).apply(); }

    public int getExamStartSoundType() { return sp.getInt("exam_start_sound_type", 4); }
    public void setExamStartSoundType(int v) { sp.edit().putInt("exam_start_sound_type", v).apply(); }

    public int getExamStartLeadMinutes() { return Math.max(1, Math.min(120, sp.getInt("exam_start_lead_min", 10))); }
    public void setExamStartLeadMinutes(int m) { sp.edit().putInt("exam_start_lead_min", Math.max(1, Math.min(120, m))).apply(); }

    public boolean isNotifExamNowEnabled() { return sp.getBoolean("notif_exam_now", true); }
    public void setNotifExamNowEnabled(boolean v) { sp.edit().putBoolean("notif_exam_now", v).apply(); }

    public int getExamStartVibratePattern() { return sp.getInt("exam_start_vib_pat", 2); }
    public void setExamStartVibratePattern(int v) { sp.edit().putInt("exam_start_vib_pat", v).apply(); }

    // ---- Notifikasi Ujian Selesai ----
    public boolean isNotifExamEndEnabled() { return sp.getBoolean("notif_exam_end", true); }
    public void setNotifExamEndEnabled(boolean v) { sp.edit().putBoolean("notif_exam_end", v).apply(); }

    public boolean isVibrateExamEndEnabled() { return sp.getBoolean("vibrate_exam_end", true); }
    public void setVibrateExamEndEnabled(boolean v) { sp.edit().putBoolean("vibrate_exam_end", v).apply(); }

    public boolean isSoundExamEndEnabled() { return sp.getBoolean("sound_exam_end", true); }
    public void setSoundExamEndEnabled(boolean v) { sp.edit().putBoolean("sound_exam_end", v).apply(); }

    public int getExamEndSoundType() { return sp.getInt("exam_end_sound_type", 3); }
    public void setExamEndSoundType(int v) { sp.edit().putInt("exam_end_sound_type", v).apply(); }

    public int getExamEndVibratePattern() { return sp.getInt("exam_end_vib_pat", 2); }
    public void setExamEndVibratePattern(int v) { sp.edit().putInt("exam_end_vib_pat", v).apply(); }

    public boolean isNotifAllStudentsDoneEnabled() { return sp.getBoolean("notif_all_students_done", true); }
    public void setNotifAllStudentsDoneEnabled(boolean v) { sp.edit().putBoolean("notif_all_students_done", v).apply(); }

    // ---- Audio Alarm Custom Android (Per Kejadian) ----
    public String getCustomSoundUri(String eventKey) {
        return sp.getString("custom_sound_uri_" + eventKey, "");
    }
    public void setCustomSoundUri(String eventKey, String uri) {
        sp.edit().putString("custom_sound_uri_" + eventKey, uri != null ? uri : "").apply();
    }

    public String getCustomSoundName(String eventKey) {
        return sp.getString("custom_sound_name_" + eventKey, "");
    }
    public void setCustomSoundName(String eventKey, String name) {
        sp.edit().putString("custom_sound_name_" + eventKey, name != null ? name : "").apply();
    }

    // ---- Penyimpanan Data Offline ----
    public boolean isOfflineCacheEnabled() { return sp.getBoolean("offline_cache_enabled", true); }
    public void setOfflineCacheEnabled(boolean v) { sp.edit().putBoolean("offline_cache_enabled", v).apply(); }

    public String getLastDataSyncAt() { return sp.getString("last_data_sync_at", "-"); }
    public void setLastDataSyncAt(String v) { sp.edit().putString("last_data_sync_at", v).apply(); }

    // ---- Notifikasi Tukar Ruang / Oper Tugas ----
    public boolean isNotifSwapEnabled() { return sp.getBoolean("notif_swap", true); }
    public void setNotifSwapEnabled(boolean v) { sp.edit().putBoolean("notif_swap", v).apply(); }

    // ---- Sesi Pengawas (Persist agar tidak perlu login ulang saat restart) ----
    public String getSessionJson() { return sp.getString("session_json", ""); }
    public String getSessionToken() { return sp.getString("session_token", ""); }
    public String getSessionUsername() { return sp.getString("session_username", ""); }
    public String getSessionName() { return sp.getString("session_name", ""); }

    public void saveSession(String json, String token, String username, String nama) {
        sp.edit()
                .putString("session_json", json)
                .putString("session_token", token)
                .putString("session_username", username)
                .putString("session_name", nama)
                .apply();
    }

    public void clearSession() {
        sp.edit()
                .remove("session_json")
                .remove("session_token")
                .remove("session_username")
                .remove("session_name")
                .remove("notified_violations_json")
                .remove("notified_suspended_json")
                .apply();
    }

    // ---- State Dedup Event ----
    public String getLastKnownToken() { return sp.getString("last_known_token", ""); }
    public void setLastKnownToken(String tok) { sp.edit().putString("last_known_token", tok).apply(); }

    public int getLastSwapIncomingCount() { return sp.getInt("last_swap_incoming_count", 0); }
    public void setLastSwapIncomingCount(int c) { sp.edit().putInt("last_swap_incoming_count", c).apply(); }

    public String getNotifiedViolationsJson() { return sp.getString("notified_violations_json", ""); }
    public void setNotifiedViolationsJson(String j) { sp.edit().putString("notified_violations_json", j).apply(); }

    public String getNotifiedSuspendedJson() { return sp.getString("notified_suspended_json", ""); }
    public void setNotifiedSuspendedJson(String j) { sp.edit().putString("notified_suspended_json", j).apply(); }

    public String getNotifiedExamStartsJson() { return sp.getString("notified_exam_starts_json", ""); }
    public void setNotifiedExamStartsJson(String j) { sp.edit().putString("notified_exam_starts_json", j).apply(); }

    public String getNotifiedExamEndsJson() { return sp.getString("notified_exam_ends_json", ""); }
    public void setNotifiedExamEndsJson(String j) { sp.edit().putString("notified_exam_ends_json", j).apply(); }

    public String getLastDutyStatus() { return sp.getString("last_duty_status", ""); }
    public void setLastDutyStatus(String v) { sp.edit().putString("last_duty_status", v != null ? v : "").apply(); }

    public String getLastActiveSlotDesc() { return sp.getString("last_active_slot_desc", ""); }
    public void setLastActiveSlotDesc(String v) { sp.edit().putString("last_active_slot_desc", v != null ? v : "").apply(); }

    public int getLastIncompleteCount() { return sp.getInt("last_incomplete_count", -1); }
    public void setLastIncompleteCount(int v) { sp.edit().putInt("last_incomplete_count", v).apply(); }

    // ---- Posisi Tombol Gear Mengambang ----
    public float getFloatingBtnX() { return sp.getFloat("float_btn_x", -1f); }
    public float getFloatingBtnY() { return sp.getFloat("float_btn_y", -1f); }
    public void setFloatingBtnPos(float x, float y) {
        sp.edit().putFloat("float_btn_x", x).putFloat("float_btn_y", y).apply();
    }
}
)CBTGEN";

const char* TPL_OFFLINE_DATA_STORE_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.content.Context;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

/**
 * Penyimpanan data offline terpadu di internal storage (filesDir/offline_data).
 * - Menyimpan snapshot seluruh data GET API (branding, live, berita acara, tukar ruang).
 * - Menampung antrean perubahan POST saat offline (berita acara & aksi pengawas).
 * - Otomatis menyinkronkan antrean ke server segera saat perangkat kembali online.
 */
public class OfflineDataStore {

    private static final String DIR_NAME = "offline_data";
    private static final String QUEUE_FILE = "pending_sync_queue.json";
    private static final Object IO_LOCK = new Object();

    public static class SyncResult {
        public final int syncedCount;
        public final int remainingCount;
        public final boolean authExpired;

        public SyncResult(int syncedCount, int remainingCount, boolean authExpired) {
            this.syncedCount = syncedCount;
            this.remainingCount = remainingCount;
            this.authExpired = authExpired;
        }
    }

    private static File getDir(Context ctx) {
        File dir = new File(ctx.getApplicationContext().getFilesDir(), DIR_NAME);
        if (!dir.exists()) {
            //noinspection ResultOfMethodCallIgnored
            dir.mkdirs();
        }
        return dir;
    }

    public static String mapApiKey(String urlOrPath) {
        if (urlOrPath == null) return "";
        String u = urlOrPath.toLowerCase(Locale.US);
        if (u.contains("/api/branding")) return "api_branding";
        if (u.contains("/api/proctor/live")) return "api_proctor_live";
        if (u.contains("/api/proctor/berita-acara")) return "api_proctor_berita_acara";
        if (u.contains("/api/proctor/swaps")) return "api_proctor_swaps";
        return "";
    }

    private static String normalizeApiPath(String urlOrPath) {
        if (urlOrPath == null) return "";
        String trimmed = urlOrPath.trim();
        int apiIdx = trimmed.indexOf("/api/");
        if (apiIdx >= 0) return trimmed.substring(apiIdx);
        return trimmed;
    }

    private static String resolveFullUrl(PrefsManager prefs, String urlOrPath) {
        if (urlOrPath == null) return prefs.getServerUrl();
        String t = urlOrPath.trim();
        if (t.startsWith("http://") || t.startsWith("https://")) return t;
        return AppConfig.apiUrl(prefs.getServerUrl(), t);
    }

    /** Simpan snapshot JSON API ke internal storage secara atomik. */
    public static void saveApiSnapshot(Context ctx, String urlOrPath, String jsonText) {
        if (ctx == null || jsonText == null || jsonText.trim().isEmpty()) return;
        PrefsManager prefs = new PrefsManager(ctx);
        if (!prefs.isOfflineCacheEnabled()) return;

        String key = mapApiKey(urlOrPath);
        if (key.isEmpty()) return;

        synchronized (IO_LOCK) {
            try {
                String toWrite = jsonText;
                if ("api_proctor_live".equals(key)) {
                    JSONObject obj = new JSONObject(jsonText);
                    if (!obj.optBoolean("changed", true)) {
                        // Respon ringan (changed=false): jangan timpa snapshot penuh, cukup perbarui token & clock
                        patchLiveSnapshotMetaLocked(ctx, obj);
                        return;
                    }
                    obj.put("changed", true);
                    toWrite = obj.toString();
                } else {
                    // Validasi JSON valid sebelum menimpa cache
                    new JSONObject(jsonText);
                }
                writeFileAtomicLocked(new File(getDir(ctx), key + ".json"), toWrite);
                String nowStr = new SimpleDateFormat("dd/MM/yyyy HH:mm:ss", Locale.US).format(new Date());
                prefs.setLastDataSyncAt(nowStr);
            } catch (Exception ignored) {}
        }
    }

    private static void patchLiveSnapshotMetaLocked(Context ctx, JSONObject partial) {
        File f = new File(getDir(ctx), "api_proctor_live.json");
        if (!f.exists()) return;
        try {
            String existing = readFileTextLocked(f);
            if (existing.isEmpty()) return;
            JSONObject full = new JSONObject(existing);
            if (partial.has("tokenInfo")) full.put("tokenInfo", partial.get("tokenInfo"));
            if (partial.has("serverEpochMs")) full.put("serverEpochMs", partial.get("serverEpochMs"));
            if (partial.has("pendingSwapIncomingCount")) {
                full.put("pendingSwapIncomingCount", partial.get("pendingSwapIncomingCount"));
            }
            full.put("changed", true);
            writeFileAtomicLocked(f, full.toString());
        } catch (Exception ignored) {}
    }

    /** Baca snapshot JSON API dari internal storage saat offline. */
    public static String readApiSnapshot(Context ctx, String urlOrPath) {
        if (ctx == null) return "";
        String key = mapApiKey(urlOrPath);
        if (key.isEmpty()) return "";
        synchronized (IO_LOCK) {
            File f = new File(getDir(ctx), key + ".json");
            return readFileTextLocked(f);
        }
    }

    /** Masukkan perubahan POST saat offline ke antrean sinkronisasi persisten. */
    public static boolean enqueueOfflinePost(Context ctx, String urlOrPath, String bodyJson) {
        if (ctx == null || urlOrPath == null) return false;
        PrefsManager prefs = new PrefsManager(ctx);
        if (!prefs.isOfflineCacheEnabled()) return false;

        String path = normalizeApiPath(urlOrPath);
        if (path.isEmpty()) return false;
        String safeBody = (bodyJson == null || bodyJson.trim().isEmpty()) ? "{}" : bodyJson;

        synchronized (IO_LOCK) {
            try {
                JSONArray queue = readQueueLocked(ctx);
                JSONArray nextQueue = new JSONArray();
                boolean isBa = path.toLowerCase(Locale.US).contains("/api/proctor/berita-acara");

                for (int i = 0; i < queue.length(); i++) {
                    JSONObject item = queue.optJSONObject(i);
                    if (item == null) continue;
                    // Untuk Berita Acara, cukup simpan versi editan paling akhir
                    if (isBa && path.equalsIgnoreCase(item.optString("path", ""))) {
                        continue;
                    }
                    nextQueue.put(item);
                }

                JSONObject entry = new JSONObject();
                entry.put("path", path);
                entry.put("body", safeBody);
                entry.put("createdAt", System.currentTimeMillis());
                nextQueue.put(entry);

                while (nextQueue.length() > 100) {
                    nextQueue.remove(0);
                }

                writeFileAtomicLocked(new File(getDir(ctx), QUEUE_FILE), nextQueue.toString());

                // Perbarui langsung cache lokal Berita Acara agar langsung terlihat saat reload offline
                if (isBa) {
                    writeFileAtomicLocked(new File(getDir(ctx), "api_proctor_berita_acara.json"), safeBody);
                }
                return true;
            } catch (Exception e) {
                return false;
            }
        }
    }

    public static int getPendingCount(Context ctx) {
        if (ctx == null) return 0;
        synchronized (IO_LOCK) {
            return readQueueLocked(ctx).length();
        }
    }

    /** Kirim seluruh antrean POST offline ke server begitu perangkat kembali online. */
    public static SyncResult flushPendingQueue(Context ctx) {
        if (ctx == null) return new SyncResult(0, 0, false);
        PrefsManager prefs = new PrefsManager(ctx);
        String token = prefs.getSessionToken();

        JSONArray snapshot;
        synchronized (IO_LOCK) {
            snapshot = readQueueLocked(ctx);
        }
        if (snapshot.length() == 0) {
            return new SyncResult(0, 0, false);
        }
        if (token.isEmpty()) {
            return new SyncResult(0, snapshot.length(), false);
        }

        int synced = 0;
        boolean authExpired = false;
        JSONArray remaining = new JSONArray();

        for (int i = 0; i < snapshot.length(); i++) {
            JSONObject item = snapshot.optJSONObject(i);
            if (item == null) continue;
            if (authExpired) {
                remaining.put(item);
                continue;
            }

            String path = item.optString("path", "");
            String body = item.optString("body", "{}");
            HttpURLConnection conn = null;
            try {
                String fullUrl = resolveFullUrl(prefs, path);
                conn = (HttpURLConnection) new URL(fullUrl).openConnection();
                conn.setRequestMethod("POST");
                conn.setConnectTimeout(8000);
                conn.setReadTimeout(10000);
                conn.setDoOutput(true);
                conn.setUseCaches(false);
                conn.setRequestProperty("Content-Type", "application/json; charset=UTF-8");
                conn.setRequestProperty("X-ExamBrow-Auth", token);

                byte[] payload = body.getBytes(StandardCharsets.UTF_8);
                try (OutputStream os = conn.getOutputStream()) {
                    os.write(payload);
                    os.flush();
                }

                int code = conn.getResponseCode();
                if (code >= 200 && code < 300) {
                    synced++;
                } else if (code == HttpURLConnection.HTTP_UNAUTHORIZED) {
                    authExpired = true;
                    remaining.put(item);
                } else if (code >= 400 && code < 500) {
                    // Request lama tidak valid/sudah kadaluarsa di server -> buang agar tidak macet
                    synced++;
                } else {
                    remaining.put(item);
                }
            } catch (Exception e) {
                remaining.put(item);
            } finally {
                if (conn != null) conn.disconnect();
            }
        }

        synchronized (IO_LOCK) {
            try {
                writeFileAtomicLocked(new File(getDir(ctx), QUEUE_FILE), remaining.toString());
                if (synced > 0) {
                    String nowStr = new SimpleDateFormat("dd/MM/yyyy HH:mm:ss", Locale.US).format(new Date());
                    prefs.setLastDataSyncAt(nowStr);
                }
            } catch (Exception ignored) {}
        }

        return new SyncResult(synced, remaining.length(), authExpired);
    }

    public static void clearAllOfflineData(Context ctx) {
        if (ctx == null) return;
        synchronized (IO_LOCK) {
            File dir = getDir(ctx);
            File[] files = dir.listFiles();
            if (files != null) {
                for (File f : files) {
                    //noinspection ResultOfMethodCallIgnored
                    f.delete();
                }
            }
            new PrefsManager(ctx).setLastDataSyncAt("-");
        }
    }

    public static String formatOfflineSummary(Context ctx) {
        PrefsManager prefs = new PrefsManager(ctx);
        int fileCount = 0;
        long totalBytes = 0;
        int pending;
        synchronized (IO_LOCK) {
            File[] files = getDir(ctx).listFiles();
            if (files != null) {
                for (File f : files) {
                    if (f.isFile() && !QUEUE_FILE.equals(f.getName()) && !f.getName().endsWith(".tmp")) {
                        fileCount++;
                        totalBytes += f.length();
                    }
                }
            }
            pending = readQueueLocked(ctx).length();
        }
        long kb = Math.max(0, (totalBytes + 512) / 1024);
        return "Data Offline Tersimpan: " + fileCount + " modul (" + kb + " KB)\n"
                + "Antrean Sinkron: " + pending + " item • Sinkron Terakhir: " + prefs.getLastDataSyncAt();
    }

    private static JSONArray readQueueLocked(Context ctx) {
        String txt = readFileTextLocked(new File(getDir(ctx), QUEUE_FILE));
        if (txt.isEmpty()) return new JSONArray();
        try {
            return new JSONArray(txt);
        } catch (Exception e) {
            return new JSONArray();
        }
    }

    private static String readFileTextLocked(File f) {
        if (!f.exists() || !f.isFile()) return "";
        try (FileInputStream fis = new FileInputStream(f)) {
            ByteArrayOutputStream bos = new ByteArrayOutputStream();
            byte[] buf = new byte[4096];
            int n;
            while ((n = fis.read(buf)) != -1) {
                bos.write(buf, 0, n);
            }
            return bos.toString("UTF-8");
        } catch (Exception e) {
            return "";
        }
    }

    private static void writeFileAtomicLocked(File dst, String content) throws Exception {
        File tmp = new File(dst.getParentFile(), dst.getName() + ".tmp");
        byte[] data = content.getBytes(StandardCharsets.UTF_8);
        try (FileOutputStream fos = new FileOutputStream(tmp, false)) {
            fos.write(data);
            fos.flush();
        }
        if (dst.exists()) {
            //noinspection ResultOfMethodCallIgnored
            dst.delete();
        }
        if (!tmp.renameTo(dst)) {
            try (FileOutputStream fos = new FileOutputStream(dst, false)) {
                fos.write(data);
                fos.flush();
            }
            //noinspection ResultOfMethodCallIgnored
            tmp.delete();
        }
    }
}
)CBTGEN";

const char* TPL_WEB_CACHE_MANAGER_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.content.Context;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Mengelola penyimpanan lokal pengawas.html di internal storage aplikasi,
 * seeding pertama kali dari assets, upload manual, validasi integritas SHA-256,
 * auto-update aman saat terkoneksi, dan injeksi JS Bridge non-destruktif.
 */
public class WebCacheManager {

    public enum UpdateStatus {
        UPDATED,
        ALREADY_LATEST,
        OFFLINE_OR_ERROR,
        INVALID_CONTENT
    }

    public static class UpdateResult {
        public final UpdateStatus status;
        public final String message;
        public final long byteSize;
        public final String shaShort;

        public UpdateResult(UpdateStatus status, String message, long byteSize, String shaShort) {
            this.status = status;
            this.message = message;
            this.byteSize = byteSize;
            this.shaShort = shaShort;
        }
    }

    public static File getCacheFile(Context ctx) {
        File dir = new File(ctx.getFilesDir(), AppConfig.CACHE_DIR_NAME);
        if (!dir.exists()) {
            //noinspection ResultOfMethodCallIgnored
            dir.mkdirs();
        }
        return new File(dir, AppConfig.CACHE_FILE_NAME);
    }

    private static File getTempFile(Context ctx) {
        File dir = new File(ctx.getFilesDir(), AppConfig.CACHE_DIR_NAME);
        if (!dir.exists()) {
            //noinspection ResultOfMethodCallIgnored
            dir.mkdirs();
        }
        return new File(dir, AppConfig.CACHE_TEMP_NAME);
    }

    /** Seed file pengawas.html ke storage saat pertama kali aplikasi dijalankan. */
    public static synchronized boolean ensureSeeded(Context ctx) {
        PrefsManager prefs = new PrefsManager(ctx);
        File target = getCacheFile(ctx);
        boolean shouldSeed = !target.exists() || target.length() < 200;
        if (!shouldSeed && AppConfig.VERSION_CODE > prefs.getCachedBundledVersion()
                && "assets".equals(prefs.getCachedHtmlSource())) {
            shouldSeed = true;
        }
        if (shouldSeed) {
            return resetToBundledAsset(ctx);
        }
        return true;
    }

    /** Pulihkan pengawas.html ke versi bawaan APK di folder assets. */
    public static synchronized boolean resetToBundledAsset(Context ctx) {
        try (InputStream is = ctx.getAssets().open(AppConfig.CACHE_FILE_NAME)) {
            byte[] data = readAllBytes(is, 8 * 1024 * 1024);
            if (data.length > 0) {
                saveAtomic(ctx, data, "assets", "", "");
                new PrefsManager(ctx).setCachedBundledVersion(AppConfig.VERSION_CODE);
                return true;
            }
        } catch (Exception ignored) {}
        return false;
    }

    /** Simpan file pengawas.html dari upload manual pengguna di ponsel. */
    public static synchronized boolean saveUploadedHtml(Context ctx, byte[] data) {
        if (!looksLikeValidHtml(data)) return false;
        try {
            saveAtomic(ctx, data, "manual_upload", "", "");
            return true;
        } catch (Exception e) {
            return false;
        }
    }

    /** Baca byte mentah file pengawas.html dari internal storage. */
    public static synchronized byte[] readCachedHtmlBytes(Context ctx) {
        ensureSeeded(ctx);
        File f = getCacheFile(ctx);
        if (f.exists()) {
            try (FileInputStream fis = new FileInputStream(f)) {
                return readAllBytes(fis, 8 * 1024 * 1024);
            } catch (Exception ignored) {}
        }
        try (InputStream is = ctx.getAssets().open(AppConfig.CACHE_FILE_NAME)) {
            return readAllBytes(is, 8 * 1024 * 1024);
        } catch (Exception e) {
            return "<!DOCTYPE html><html><body><h3>Gagal memuat cache pengawas.html</h3></body></html>"
                    .getBytes(StandardCharsets.UTF_8);
        }
    }

    /** Sisipkan bridge JS tepat di awal <head> tanpa merusak file cache asli. */
    public static byte[] buildInjectedHtml(Context ctx) {
        byte[] raw = readCachedHtmlBytes(ctx);
        String html = new String(raw, StandardCharsets.UTF_8);
        String bridge = buildBridgeScriptTag();

        Pattern headPat = Pattern.compile("<head(\\s[^>]*)?>", Pattern.CASE_INSENSITIVE);
        Matcher m = headPat.matcher(html);
        String result;
        if (m.find()) {
            int pos = m.end();
            result = html.substring(0, pos) + "\n" + bridge + "\n" + html.substring(pos);
        } else {
            result = bridge + "\n" + html;
        }
        return result.getBytes(StandardCharsets.UTF_8);
    }

    /**
     * Cek & unduh pembaruan pengawas.html dari server saat terkoneksi.
     * Hanya menimpa cache jika HTTP 200, text/html, lolos signature, dan SHA-256 berbeda.
     */
    public static UpdateResult checkAndUpdateFromServer(Context ctx, boolean forceDownload) {
        PrefsManager prefs = new PrefsManager(ctx);
        String urlStr = prefs.getServerUrl();
        HttpURLConnection conn = null;
        try {
            URL url = new URL(urlStr);
            conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("GET");
            conn.setConnectTimeout(10000);
            conn.setReadTimeout(15000);
            conn.setUseCaches(false);
            conn.setInstanceFollowRedirects(true);
            conn.setRequestProperty("User-Agent", "CBT-Pengawas-Android/" + AppConfig.VERSION_NAME);
            conn.setRequestProperty("Accept", "text/html,application/xhtml+xml");

            if (!forceDownload) {
                String etag = prefs.getCachedHtmlEtag();
                String lastMod = prefs.getCachedHtmlLastMod();
                if (!etag.isEmpty()) conn.setRequestProperty("If-None-Match", etag);
                if (!lastMod.isEmpty()) conn.setRequestProperty("If-Modified-Since", lastMod);
            }

            int code = conn.getResponseCode();
            if (code == HttpURLConnection.HTTP_NOT_MODIFIED) {
                return new UpdateResult(
                        UpdateStatus.ALREADY_LATEST,
                        "Versi pengawas.html sudah paling baru (304).",
                        getCacheFile(ctx).length(),
                        shortSha(prefs.getCachedHtmlHash())
                );
            }
            if (code != HttpURLConnection.HTTP_OK) {
                return new UpdateResult(
                        UpdateStatus.OFFLINE_OR_ERROR,
                        "Server merespon HTTP " + code + " — memakai cache lokal.",
                        getCacheFile(ctx).length(),
                        shortSha(prefs.getCachedHtmlHash())
                );
            }

            String contentType = conn.getContentType();
            if (contentType != null && !contentType.toLowerCase(Locale.US).contains("html")) {
                return new UpdateResult(
                        UpdateStatus.INVALID_CONTENT,
                        "Respon server bukan HTML (" + contentType + ").",
                        getCacheFile(ctx).length(),
                        shortSha(prefs.getCachedHtmlHash())
                );
            }

            byte[] downloaded;
            try (InputStream is = conn.getInputStream()) {
                downloaded = readAllBytes(is, 8 * 1024 * 1024);
            }

            if (!looksLikeValidPengawasPage(downloaded)) {
                return new UpdateResult(
                        UpdateStatus.INVALID_CONTENT,
                        "Konten HTML tidak valid / halaman portal — cache lokal dipertahankan.",
                        getCacheFile(ctx).length(),
                        shortSha(prefs.getCachedHtmlHash())
                );
            }

            String newSha = sha256Hex(downloaded);
            String oldSha = prefs.getCachedHtmlHash();
            String respEtag = conn.getHeaderField("ETag");
            String respLastMod = conn.getHeaderField("Last-Modified");

            if (!forceDownload && !oldSha.isEmpty() && newSha.equalsIgnoreCase(oldSha)) {
                if (respEtag != null && !respEtag.isEmpty()) prefs.setCachedHtmlEtag(respEtag);
                if (respLastMod != null && !respLastMod.isEmpty()) prefs.setCachedHtmlLastMod(respLastMod);
                return new UpdateResult(
                        UpdateStatus.ALREADY_LATEST,
                        "Versi pengawas.html sudah paling baru.",
                        downloaded.length,
                        shortSha(newSha)
                );
            }

            saveAtomic(ctx, downloaded, "server_auto", respEtag, respLastMod);
            return new UpdateResult(
                    UpdateStatus.UPDATED,
                    "pengawas.html berhasil diperbarui otomatis dari server!",
                    downloaded.length,
                    shortSha(newSha)
            );
        } catch (Exception e) {
            return new UpdateResult(
                    UpdateStatus.OFFLINE_OR_ERROR,
                    "Gagal menghubungi server (" + e.getClass().getSimpleName() + ") — memakai cache lokal.",
                    getCacheFile(ctx).length(),
                    shortSha(prefs.getCachedHtmlHash())
            );
        } finally {
            if (conn != null) conn.disconnect();
        }
    }

    /** Ping ringan server (dengan timeout aman untuk Tailscale Funnel + fallback URL utama). */
    public static boolean pingServer(Context ctx) {
        PrefsManager prefs = new PrefsManager(ctx);
        String serverUrl = prefs.getServerUrl();
        String[] targets = new String[] {
                AppConfig.apiUrl(serverUrl, "/api/branding"),
                serverUrl
        };
        for (String target : targets) {
            HttpURLConnection conn = null;
            try {
                URL url = new URL(target);
                conn = (HttpURLConnection) url.openConnection();
                conn.setRequestMethod("GET");
                conn.setConnectTimeout(9000);
                conn.setReadTimeout(9000);
                conn.setUseCaches(false);
                conn.setInstanceFollowRedirects(true);
                conn.setRequestProperty("User-Agent", "CBT-Pengawas-Android/" + AppConfig.VERSION_NAME);
                int code = conn.getResponseCode();
                if (code >= 200 && code < 500) {
                    return true;
                }
            } catch (Exception ignored) {
            } finally {
                if (conn != null) conn.disconnect();
            }
        }
        return false;
    }

    /** Diagnosa detail koneksi ke server (untuk tombol Tes Koneksi di Pengaturan). */
    public static String testServerConnection(Context ctx) {
        PrefsManager prefs = new PrefsManager(ctx);
        String serverUrl = prefs.getServerUrl();
        String apiTest = AppConfig.apiUrl(serverUrl, "/api/branding");
        HttpURLConnection conn = null;
        long t0 = System.currentTimeMillis();
        try {
            URL url = new URL(apiTest);
            conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("GET");
            conn.setConnectTimeout(10000);
            conn.setReadTimeout(10000);
            conn.setUseCaches(false);
            conn.setInstanceFollowRedirects(true);
            conn.setRequestProperty("User-Agent", "CBT-Pengawas-Android/" + AppConfig.VERSION_NAME);
            int code = conn.getResponseCode();
            long ms = System.currentTimeMillis() - t0;
            return "TERHUBUNG!\nURL: " + apiTest + "\nHTTP Status: " + code + " (" + ms + " ms)";
        } catch (Exception e) {
            long ms = System.currentTimeMillis() - t0;
            return "GAGAL TERHUBUNG (" + ms + " ms)\nURL: " + apiTest
                    + "\nDetail: " + e.getClass().getSimpleName() + ": " + e.getMessage()
                    + "\n\nPastikan server ExamBrow & Tailscale Funnel aktif serta internet ponsel lancar.";
        } finally {
            if (conn != null) conn.disconnect();
        }
    }

    public static String formatSummary(Context ctx) {
        PrefsManager prefs = new PrefsManager(ctx);
        File f = getCacheFile(ctx);
        long kb = Math.max(0, f.length() / 1024);
        String src = prefs.getCachedHtmlSource();
        String srcLabel = "server_auto".equals(src) ? "Auto-Update Server"
                : ("manual_upload".equals(src) ? "Upload Manual" : "Bawaan APK (Assets)");
        return "Sumber: " + srcLabel + " • Ukuran: " + kb + " KB\n"
                + "SHA-256: " + shortSha(prefs.getCachedHtmlHash()) + " • Update: " + prefs.getCachedHtmlUpdatedAt();
    }

    private static synchronized void saveAtomic(Context ctx, byte[] data, String source,
                                                String etag, String lastMod) throws Exception {
        File tmp = getTempFile(ctx);
        File dst = getCacheFile(ctx);
        try (FileOutputStream fos = new FileOutputStream(tmp, false)) {
            fos.write(data);
            fos.flush();
            fos.getFD().sync();
        }
        if (dst.exists()) {
            //noinspection ResultOfMethodCallIgnored
            dst.delete();
        }
        if (!tmp.renameTo(dst)) {
            try (FileOutputStream fos = new FileOutputStream(dst, false)) {
                fos.write(data);
                fos.flush();
            }
            //noinspection ResultOfMethodCallIgnored
            tmp.delete();
        }

        PrefsManager prefs = new PrefsManager(ctx);
        prefs.setCachedHtmlHash(sha256Hex(data));
        prefs.setCachedHtmlSource(source);
        prefs.setCachedHtmlEtag(etag != null ? etag : "");
        prefs.setCachedHtmlLastMod(lastMod != null ? lastMod : "");
        String nowStr = new SimpleDateFormat("dd/MM/yyyy HH:mm", Locale.US).format(new Date());
        prefs.setCachedHtmlUpdatedAt(nowStr);
    }

    private static boolean looksLikeValidHtml(byte[] data) {
        if (data == null || data.length < 100) return false;
        String s = new String(data, 0, Math.min(data.length, 4096), StandardCharsets.UTF_8)
                .toLowerCase(Locale.US);
        return s.contains("<html") || s.contains("<!doctype html");
    }

    private static boolean looksLikeValidPengawasPage(byte[] data) {
        if (data == null || data.length < 1200) return false;
        String s = new String(data, StandardCharsets.UTF_8).toLowerCase(Locale.US);
        return s.contains("exambrow") && (s.contains("viewlogin") || s.contains("livesessionbody") || s.contains("pengawas"));
    }

    private static byte[] readAllBytes(InputStream is, int maxBytes) throws Exception {
        ByteArrayOutputStream bos = new ByteArrayOutputStream();
        byte[] buf = new byte[8192];
        int n;
        int total = 0;
        while ((n = is.read(buf)) != -1) {
            total += n;
            if (total > maxBytes) {
                throw new IllegalStateException("Ukuran file melebihi batas aman 8MB.");
            }
            bos.write(buf, 0, n);
        }
        return bos.toByteArray();
    }

    private static String sha256Hex(byte[] data) {
        try {
            MessageDigest md = MessageDigest.getInstance("SHA-256");
            byte[] dig = md.digest(data);
            StringBuilder sb = new StringBuilder(dig.length * 2);
            for (byte b : dig) {
                sb.append(String.format(Locale.US, "%02x", b & 0xff));
            }
            return sb.toString();
        } catch (Exception e) {
            return String.valueOf(data.length);
        }
    }

    private static String shortSha(String full) {
        if (full == null || full.isEmpty()) return "-";
        return full.length() > 12 ? full.substring(0, 12) : full;
    }

    private static String buildBridgeScriptTag() {
        return "<script>(function(){"
                + "if(window.__cbtBridgeInstalled)return;window.__cbtBridgeInstalled=true;"
                + "var B=window.AndroidBridge;"
                + "try{var s=(B&&B.getSavedSessionJson)?B.getSavedSessionJson():'';"
                + "if(s&&!sessionStorage.getItem('exambrow_proctor_session')){sessionStorage.setItem('exambrow_proctor_session',s);}}catch(e){}"
                + "try{var oS=Storage.prototype.setItem,oR=Storage.prototype.removeItem;"
                + "Storage.prototype.setItem=function(k,v){oS.call(this,k,v);"
                + "if(this===window.sessionStorage&&k==='exambrow_proctor_session'){try{B&&B.onSessionChanged(String(v||''));}catch(e){}}};"
                + "Storage.prototype.removeItem=function(k){oR.call(this,k);"
                + "if(this===window.sessionStorage&&k==='exambrow_proctor_session'){try{B&&B.onSessionChanged('');}catch(e){}}};}catch(e){}"
                + "try{if(window.fetch){var oF=window.fetch.bind(window);"
                + "function isGetCache(u){return u.indexOf('/api/branding')!==-1||u.indexOf('/api/proctor/live')!==-1||u.indexOf('/api/proctor/berita-acara')!==-1||u.indexOf('/api/proctor/swaps')!==-1;}"
                + "function isPostQueue(u){return (u.indexOf('/api/proctor/')!==-1||u.indexOf('/api/admin/')!==-1)&&u.indexOf('/api/admin/login')===-1&&u.indexOf('/api/admin/logout')===-1;}"
                + "function mkResp(txt,off){var h={'Content-Type':'application/json'};if(off)h['X-CBT-Offline-Cache']='1';return new Response(txt,{status:200,headers:h});}"
                + "window.fetch=function(inp,ini){"
                + "var u=typeof inp==='string'?inp:(inp&&inp.url?inp.url:'');"
                + "var m=(ini&&ini.method?String(ini.method):((typeof inp!=='string'&&inp&&inp.method)?String(inp.method):'GET')).toUpperCase();"
                + "var offOn=!(B&&B.isOfflineCacheEnabled)||B.isOfflineCacheEnabled();"
                + "return oF(inp,ini).then(function(r){try{"
                + "if(r.status===401&&u.indexOf('/api/proctor/live')!==-1){try{B&&B.onSessionChanged('');}catch(e){}}"
                + "else if(r.ok){"
                + "if(isGetCache(u)||isPostQueue(u)){try{B&&B.onNetworkStateHint(true);}catch(e){}}"
                + "if(m==='GET'&&isGetCache(u)){r.clone().text().then(function(t){try{"
                + "if(u.indexOf('/api/proctor/live')!==-1){B&&B.onLivePayload(t);}"
                + "if(offOn&&B&&B.saveOfflineApiData){B.saveOfflineApiData(u,t);}"
                + "}catch(e){}}).catch(function(){});}"
                + "}else if(offOn&&m==='GET'&&isGetCache(u)&&(r.status===502||r.status===503||r.status===504)){"
                + "var c5=B&&B.getOfflineApiData?B.getOfflineApiData(u):'';"
                + "if(c5){try{B&&B.onNetworkStateHint(false);}catch(e){}return mkResp(c5,true);}"
                + "}}catch(e){}return r;}).catch(function(err){"
                + "if(offOn&&B){try{B.onNetworkStateHint(false);}catch(e){}"
                + "if(m==='GET'&&isGetCache(u)&&B.getOfflineApiData){var c=B.getOfflineApiData(u);if(c)return mkResp(c,true);}"
                + "else if(m==='POST'&&isPostQueue(u)&&B.enqueueOfflinePost){"
                + "var bs=(ini&&typeof ini.body==='string')?ini.body:'{}';"
                + "if(B.enqueueOfflinePost(u,bs)){return mkResp(JSON.stringify({ok:true,offlineQueued:true}),true);}"
                + "}}throw err;});};}}catch(e){}"
                + "try{var oP=window.print?window.print.bind(window):null;"
                + "window.print=function(){if(B&&B.printCurrentPage){B.printCurrentPage();}else if(oP){oP();}};}catch(e){}"
                + "try{if(navigator.clipboard&&navigator.clipboard.writeText){var oW=navigator.clipboard.writeText.bind(navigator.clipboard);"
                + "navigator.clipboard.writeText=function(t){return oW(t).catch(function(){if(B&&B.copyToClipboard){B.copyToClipboard(String(t||''));}});};}}catch(e){}"
                + "})();</script>";
    }
}
)CBTGEN";

const char* TPL_ALARM_SOUND_HELPER_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.content.Context;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.media.MediaPlayer;
import android.media.RingtoneManager;
import android.net.Uri;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;

/**
 * Mesin suara & alarm peringatan mandiri + dukungan Audio Custom Android.
 * Mendukung sintesis PCM (Beep 3x, Sirene, Bel), nada bawaan sistem,
 * serta Audio Custom per kejadian (Ringtone/Alarm Android atau file MP3/WAV/OGG).
 */
public class AlarmSoundHelper {

    public static final int SOUND_TYPE_CUSTOM = 6;

    public static final String[] SOUND_LABELS = new String[] {
            "Mati (Hanya Notif / Getar)",
            "Beep Peringatan 3x (Tegas)",
            "Sirene Alarm Darurat (Kuat)",
            "Bel / Chime Pengingat (Ting-Tong)",
            "Alarm Bawaan Ponsel (Keras)",
            "Nada Notifikasi Bawaan Ponsel",
            "Audio Custom Android (Ringtone / MP3)"
    };

    private static final String CUSTOM_DIR = "custom_sounds";
    private static final int SAMPLE_RATE = 22050;
    private static final Object AUDIO_LOCK = new Object();
    private static volatile int currentPlayToken = 0;
    private static MediaPlayer activeMediaPlayer = null;
    private static AudioTrack activeAudioTrack = null;

    public static File getCustomSoundFile(Context ctx, String eventKey) {
        File dir = new File(ctx.getApplicationContext().getFilesDir(), CUSTOM_DIR);
        if (!dir.exists()) {
            //noinspection ResultOfMethodCallIgnored
            dir.mkdirs();
        }
        String safeKey = (eventKey == null || eventKey.trim().isEmpty()) ? "default" : eventKey.trim();
        return new File(dir, "sound_" + safeKey + ".audio");
    }

    public static boolean hasCustomSound(Context ctx, String eventKey) {
        File f = getCustomSoundFile(ctx, eventKey);
        if (f.exists() && f.length() > 100) return true;
        String uri = new PrefsManager(ctx).getCustomSoundUri(eventKey);
        return uri != null && !uri.trim().isEmpty();
    }

    public static String getCustomSoundLabel(Context ctx, String eventKey) {
        PrefsManager prefs = new PrefsManager(ctx);
        String name = prefs.getCustomSoundName(eventKey);
        if (hasCustomSound(ctx, eventKey)) {
            return (name != null && !name.isEmpty()) ? name : "Audio Custom Terpasang";
        }
        return "Belum dipilih";
    }

    /** Salin file audio (MP3/WAV/OGG/M4A) ke internal storage agar aman meski HP di-restart. */
    public static boolean saveCustomAudioFile(Context ctx, String eventKey, InputStream is, String displayName) {
        if (ctx == null || is == null) return false;
        File dst = getCustomSoundFile(ctx, eventKey);
        File tmp = new File(dst.getParentFile(), dst.getName() + ".tmp");
        try {
            long total = 0;
            byte[] buf = new byte[8192];
            try (FileOutputStream fos = new FileOutputStream(tmp, false)) {
                int n;
                while ((n = is.read(buf)) != -1) {
                    total += n;
                    if (total > 12L * 1024L * 1024L) {
                        throw new IllegalStateException("Ukuran file audio maksimal 12 MB.");
                    }
                    fos.write(buf, 0, n);
                }
                fos.flush();
            }
            if (total < 100) {
                //noinspection ResultOfMethodCallIgnored
                tmp.delete();
                return false;
            }
            if (dst.exists()) {
                //noinspection ResultOfMethodCallIgnored
                dst.delete();
            }
            if (!tmp.renameTo(dst)) {
                //noinspection ResultOfMethodCallIgnored
                tmp.delete();
                return false;
            }
            PrefsManager prefs = new PrefsManager(ctx);
            prefs.setCustomSoundUri(eventKey, "");
            prefs.setCustomSoundName(eventKey, (displayName != null && !displayName.isEmpty()) ? displayName : "Audio Custom");
            return true;
        } catch (Exception e) {
            //noinspection ResultOfMethodCallIgnored
            tmp.delete();
            return false;
        }
    }

    /** Simpan URI nada sistem Android pilihan pengguna (Ringtone / Alarm / Notifikasi). */
    public static void saveCustomRingtoneUri(Context ctx, String eventKey, String uriStr, String displayName) {
        if (ctx == null || uriStr == null || uriStr.trim().isEmpty()) return;
        File oldFile = getCustomSoundFile(ctx, eventKey);
        if (oldFile.exists()) {
            //noinspection ResultOfMethodCallIgnored
            oldFile.delete();
        }
        PrefsManager prefs = new PrefsManager(ctx);
        prefs.setCustomSoundUri(eventKey, uriStr.trim());
        prefs.setCustomSoundName(eventKey, (displayName != null && !displayName.isEmpty()) ? displayName : "Nada Sistem Android");
    }

    public static void clearCustomSound(Context ctx, String eventKey) {
        if (ctx == null) return;
        File oldFile = getCustomSoundFile(ctx, eventKey);
        if (oldFile.exists()) {
            //noinspection ResultOfMethodCallIgnored
            oldFile.delete();
        }
        PrefsManager prefs = new PrefsManager(ctx);
        prefs.setCustomSoundUri(eventKey, "");
        prefs.setCustomSoundName(eventKey, "");
    }

    /** Hentikan suara/alarm yang sedang berbunyi secara instan. */
    public static void stopCurrentAlarm() {
        currentPlayToken++;
        synchronized (AUDIO_LOCK) {
            if (activeMediaPlayer != null) {
                try {
                    if (activeMediaPlayer.isPlaying()) activeMediaPlayer.stop();
                } catch (Exception ignored) {}
                try { activeMediaPlayer.release(); } catch (Exception ignored) {}
                activeMediaPlayer = null;
            }
            if (activeAudioTrack != null) {
                try { activeAudioTrack.pause(); } catch (Exception ignored) {}
                try { activeAudioTrack.flush(); } catch (Exception ignored) {}
                try { activeAudioTrack.stop(); } catch (Exception ignored) {}
                try { activeAudioTrack.release(); } catch (Exception ignored) {}
                activeAudioTrack = null;
            }
        }
    }

    /** Putar suara/alarm sesuai preferensi tersimpan di PrefsManager. */
    public static void playWithPrefs(Context ctx, boolean eventEnabled, int soundType) {
        if (!eventEnabled || soundType <= 0) return;
        PrefsManager prefs = new PrefsManager(ctx);
        if (!prefs.isNotifSoundEnabled()) return;
        play(ctx, soundType, "", prefs.getAlarmDurationSec(), prefs.isAlarmUseAlarmStream());
    }

    /** Overload kompatibel untuk pemanggilan tanpa eventKey. */
    public static void play(Context ctx, int soundType, int durationSec, boolean useAlarmStream) {
        play(ctx, soundType, "", durationSec, useAlarmStream);
    }

    /** Putar suara/alarm secara langsung (mendukung audio custom per eventKey). */
    public static void play(Context ctx, int soundType, String eventKey, int durationSec, boolean useAlarmStream) {
        if (ctx == null || soundType <= 0) return;
        final Context appCtx = ctx.getApplicationContext();
        final int safeDur = Math.max(2, Math.min(30, durationSec));
        final String safeKey = eventKey != null ? eventKey : "";
        stopCurrentAlarm();
        final int myToken = currentPlayToken;

        Thread t = new Thread(() -> {
            try {
                if (soundType == SOUND_TYPE_CUSTOM) {
                    if (!playCustomSound(appCtx, safeKey, safeDur, useAlarmStream, myToken)) {
                        if (!playSystemTone(appCtx, true, safeDur, useAlarmStream, myToken)) {
                            playSynthesized(2, safeDur, useAlarmStream, myToken);
                        }
                    }
                } else if (soundType == 4) {
                    if (!playSystemTone(appCtx, true, safeDur, useAlarmStream, myToken)) {
                        playSynthesized(2, safeDur, useAlarmStream, myToken);
                    }
                } else if (soundType == 5) {
                    if (!playSystemTone(appCtx, false, Math.min(safeDur, 6), useAlarmStream, myToken)) {
                        playSynthesized(3, Math.min(safeDur, 4), useAlarmStream, myToken);
                    }
                } else {
                    playSynthesized(soundType, safeDur, useAlarmStream, myToken);
                }
            } catch (Exception ignored) {}
        }, "CBT-AlarmPlayer");
        t.setDaemon(true);
        t.start();
    }

    private static AudioAttributes buildAudioAttributes(boolean useAlarmStream) {
        return new AudioAttributes.Builder()
                .setUsage(useAlarmStream ? AudioAttributes.USAGE_ALARM : AudioAttributes.USAGE_NOTIFICATION_EVENT)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                .build();
    }

    private static boolean playCustomSound(Context ctx, String eventKey, int durationSec,
                                           boolean useAlarmStream, int myToken) {
        File customFile = getCustomSoundFile(ctx, eventKey);
        String customUri = new PrefsManager(ctx).getCustomSoundUri(eventKey);
        boolean hasFile = customFile.exists() && customFile.length() > 100;
        boolean hasUri = customUri != null && !customUri.trim().isEmpty();
        if (!hasFile && !hasUri) return false;

        MediaPlayer mp = null;
        FileInputStream fis = null;
        try {
            mp = new MediaPlayer();
            mp.setAudioAttributes(buildAudioAttributes(useAlarmStream));
            if (hasFile) {
                fis = new FileInputStream(customFile);
                mp.setDataSource(fis.getFD());
            } else {
                mp.setDataSource(ctx, Uri.parse(customUri));
            }
            mp.prepare();
            int clipMs = mp.getDuration();
            boolean shouldLoop = (clipMs > 0 && clipMs < 2500);
            mp.setLooping(shouldLoop);

            synchronized (AUDIO_LOCK) {
                if (myToken != currentPlayToken) {
                    mp.release();
                    return true;
                }
                activeMediaPlayer = mp;
            }

            mp.start();
            long endMs = System.currentTimeMillis() + (durationSec * 1000L);
            while (myToken == currentPlayToken && System.currentTimeMillis() < endMs) {
                if (!shouldLoop && !mp.isPlaying()) break;
                Thread.sleep(100);
            }
            return true;
        } catch (Exception e) {
            return false;
        } finally {
            if (fis != null) {
                try { fis.close(); } catch (Exception ignored) {}
            }
            synchronized (AUDIO_LOCK) {
                if (mp != null) {
                    try { if (mp.isPlaying()) mp.stop(); } catch (Exception ignored) {}
                    try { mp.release(); } catch (Exception ignored) {}
                    if (activeMediaPlayer == mp) activeMediaPlayer = null;
                }
            }
        }
    }

    private static boolean playSystemTone(Context ctx, boolean isAlarm, int durationSec,
                                          boolean useAlarmStream, int myToken) {
        Uri uri = null;
        if (isAlarm) {
            uri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_ALARM);
            if (uri == null) uri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_RINGTONE);
        }
        if (uri == null) uri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_NOTIFICATION);
        if (uri == null) return false;

        MediaPlayer mp = null;
        try {
            mp = new MediaPlayer();
            mp.setAudioAttributes(buildAudioAttributes(useAlarmStream));
            mp.setDataSource(ctx, uri);
            mp.setLooping(isAlarm);
            mp.prepare();

            synchronized (AUDIO_LOCK) {
                if (myToken != currentPlayToken) {
                    mp.release();
                    return true;
                }
                activeMediaPlayer = mp;
            }

            mp.start();
            long endMs = System.currentTimeMillis() + (durationSec * 1000L);
            while (myToken == currentPlayToken && System.currentTimeMillis() < endMs) {
                if (!isAlarm && !mp.isPlaying()) break;
                Thread.sleep(100);
            }
            return true;
        } catch (Exception e) {
            return false;
        } finally {
            synchronized (AUDIO_LOCK) {
                if (mp != null) {
                    try { if (mp.isPlaying()) mp.stop(); } catch (Exception ignored) {}
                    try { mp.release(); } catch (Exception ignored) {}
                    if (activeMediaPlayer == mp) activeMediaPlayer = null;
                }
            }
        }
    }

    private static void playSynthesized(int mode, int durationSec, boolean useAlarmStream, int myToken) {
        AudioTrack track = null;
        try {
            int minBuf = AudioTrack.getMinBufferSize(
                    SAMPLE_RATE, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
            int bufBytes = Math.max(minBuf, SAMPLE_RATE / 2);

            track = new AudioTrack.Builder()
                    .setAudioAttributes(buildAudioAttributes(useAlarmStream))
                    .setAudioFormat(new AudioFormat.Builder()
                            .setSampleRate(SAMPLE_RATE)
                            .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                            .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                            .build())
                    .setBufferSizeInBytes(bufBytes)
                    .setTransferMode(AudioTrack.MODE_STREAM)
                    .build();

            synchronized (AUDIO_LOCK) {
                if (myToken != currentPlayToken) {
                    track.release();
                    return;
                }
                activeAudioTrack = track;
            }

            track.play();
            int totalSamples = durationSec * SAMPLE_RATE;
            int chunkSize = SAMPLE_RATE / 10; // ~100ms per chunk agar stop cepat
            short[] buf = new short[chunkSize];
            double phase = 0.0;
            int pos = 0;

            while (pos < totalSamples && myToken == currentPlayToken) {
                int len = Math.min(chunkSize, totalSamples - pos);
                for (int i = 0; i < len; i++) {
                    double tSec = (double) (pos + i) / SAMPLE_RATE;
                    double sample = 0.0;

                    if (mode == 1) {
                        // Beep Peringatan 3x per siklus 1.35 detik
                        double cyc = tSec % 1.35;
                        double local = -1.0;
                        double freq = 1280.0;
                        if (cyc < 0.18) { local = cyc; freq = 1220.0; }
                        else if (cyc >= 0.28 && cyc < 0.46) { local = cyc - 0.28; freq = 1360.0; }
                        else if (cyc >= 0.56 && cyc < 0.78) { local = cyc - 0.56; freq = 1520.0; }
                        if (local >= 0.0) {
                            double env = Math.min(1.0, local / 0.015);
                            double dur = (cyc >= 0.56) ? 0.22 : 0.18;
                            env *= Math.min(1.0, Math.max(0.0, (dur - local) / 0.02));
                            sample = env * (0.78 * Math.sin(2.0 * Math.PI * freq * local)
                                    + 0.18 * Math.sin(2.0 * Math.PI * freq * 2.0 * local));
                        }
                    } else if (mode == 2) {
                        // Sirene Alarm Darurat (sapuan frekuensi 760Hz <-> 1340Hz)
                        double sweep = 0.5 - 0.5 * Math.cos(2.0 * Math.PI * tSec / 0.75);
                        double freq = 760.0 + 580.0 * sweep;
                        phase += (2.0 * Math.PI * freq) / SAMPLE_RATE;
                        if (phase > 2.0 * Math.PI * 1000.0) phase -= 2.0 * Math.PI * 1000.0;
                        double env = Math.min(1.0, tSec / 0.04);
                        double rem = (double) (totalSamples - (pos + i)) / SAMPLE_RATE;
                        env *= Math.min(1.0, Math.max(0.0, rem / 0.08));
                        sample = env * (0.76 * Math.sin(phase) + 0.18 * Math.sin(phase * 2.0));
                    } else {
                        // Bel / Chime Ting-Tong (G5 -> C6 harmonik dengan peluruhan lembut)
                        double cyc = tSec % 1.6;
                        if (tSec > Math.min((double) durationSec, 3.2)) {
                            sample = 0.0;
                        } else if (cyc < 0.50) {
                            double env = Math.min(1.0, cyc / 0.012) * Math.exp(-cyc * 4.5);
                            sample = env * (0.72 * Math.sin(2.0 * Math.PI * 784.0 * cyc)
                                    + 0.22 * Math.sin(2.0 * Math.PI * 1568.0 * cyc));
                        } else if (cyc < 1.35) {
                            double c2 = cyc - 0.50;
                            double env = Math.min(1.0, c2 / 0.012) * Math.exp(-c2 * 3.2);
                            sample = env * (0.72 * Math.sin(2.0 * Math.PI * 1046.5 * c2)
                                    + 0.22 * Math.sin(2.0 * Math.PI * 2093.0 * c2));
                        }
                    }

                    int pcm = (int) Math.round(sample * 29000.0);
                    if (pcm > 32767) pcm = 32767;
                    if (pcm < -32768) pcm = -32768;
                    buf[i] = (short) pcm;
                }

                if (myToken != currentPlayToken) break;
                int written = track.write(buf, 0, len);
                if (written <= 0) break;
                pos += len;
            }
        } catch (Exception ignored) {
        } finally {
            synchronized (AUDIO_LOCK) {
                if (track != null) {
                    try { track.stop(); } catch (Exception ignored) {}
                    try { track.release(); } catch (Exception ignored) {}
                    if (activeAudioTrack == track) activeAudioTrack = null;
                }
            }
        }
    }
}
)CBTGEN";

const char* TPL_NOTIFICATION_HELPER_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.drawable.Icon;
import android.media.AudioAttributes;
import android.os.Build;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;

/**
 * Pusat pengelolaan Notification Channel (Android 8–15),
 * notifikasi heads-up dengan tombol aksi cepat, engine getar kustom,
 * serta pemicu suara/alarm peringatan via AlarmSoundHelper.
 */
public class NotificationHelper {

    public static final String[] PATTERN_LABELS = new String[] {
            "Pendek (1x getar)",
            "Ganda (2x getar)",
            "Kuat (3x getar)",
            "Darurat (Panjang 4x)"
    };

    private static long[] getPatternArray(int id) {
        switch (id) {
            case 0: return new long[] { 0, 180 };
            case 1: return new long[] { 0, 220, 120, 220 };
            case 3: return new long[] { 0, 500, 180, 500, 180, 500, 180, 700 };
            case 2:
            default: return new long[] { 0, 350, 140, 350, 140, 460 };
        }
    }

    public static void ensureChannels(Context ctx) {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O) return;
        NotificationManager nm = (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);
        if (nm == null) return;

        // Suara & getar dikontrol penuh oleh AlarmSoundHelper dan vibrateDevice
        // agar perubahan pengaturan pengawas langsung berefek tanpa terhalang cache channel OS.
        NotificationChannel chViol = new NotificationChannel(
                AppConfig.CHANNEL_VIOLATION, "Pelanggaran Ujian", NotificationManager.IMPORTANCE_HIGH);
        chViol.setDescription("Peringatan saat peserta melakukan pelanggaran 1x atau lebih / terkunci.");
        chViol.enableLights(true);
        chViol.setLightColor(Color.RED);
        chViol.enableVibration(false);
        chViol.setSound(null, null);
        nm.createNotificationChannel(chViol);

        NotificationChannel chTok = new NotificationChannel(
                AppConfig.CHANNEL_TOKEN, "Token Ujian Baru", NotificationManager.IMPORTANCE_HIGH);
        chTok.setDescription("Pemberitahuan saat token ujian mengalami rotasi baru.");
        chTok.enableLights(true);
        chTok.setLightColor(Color.parseColor("#EA580C"));
        chTok.enableVibration(false);
        chTok.setSound(null, null);
        nm.createNotificationChannel(chTok);

        NotificationChannel chStart = new NotificationChannel(
                AppConfig.CHANNEL_EXAM_START, "Pengingat Ujian Mulai", NotificationManager.IMPORTANCE_HIGH);
        chStart.setDescription("Pengingat sebelum jadwal sesi/ujian dimulai.");
        chStart.enableLights(true);
        chStart.setLightColor(Color.parseColor("#FACC15"));
        chStart.enableVibration(false);
        chStart.setSound(null, null);
        nm.createNotificationChannel(chStart);

        NotificationChannel chEnd = new NotificationChannel(
                AppConfig.CHANNEL_EXAM_END, "Ujian Selesai", NotificationManager.IMPORTANCE_HIGH);
        chEnd.setDescription("Pemberitahuan saat waktu ujian berakhir atau seluruh peserta ruang selesai.");
        chEnd.enableLights(true);
        chEnd.setLightColor(Color.parseColor("#10B981"));
        chEnd.enableVibration(false);
        chEnd.setSound(null, null);
        nm.createNotificationChannel(chEnd);

        NotificationChannel chSwap = new NotificationChannel(
                AppConfig.CHANNEL_SWAP, "Tukar Ruang & Sesi", NotificationManager.IMPORTANCE_HIGH);
        chSwap.setDescription("Permintaan tukar ruang atau oper tugas dari rekan pengawas.");
        chSwap.enableLights(true);
        chSwap.setLightColor(Color.BLUE);
        chSwap.enableVibration(false);
        chSwap.setSound(null, null);
        nm.createNotificationChannel(chSwap);

        NotificationChannel chSvc = new NotificationChannel(
                AppConfig.CHANNEL_SERVICE, "Status Pemantauan Latar Belakang", NotificationManager.IMPORTANCE_LOW);
        chSvc.setDescription("Menjaga aplikasi tetap memantau pelanggaran, token & jadwal di belakang layar.");
        chSvc.setShowBadge(false);
        nm.createNotificationChannel(chSvc);
    }

    /** Getarkan perangkat sesuai pola pilihan pengawas (langsung berefek meski channel di-cache OS). */
    public static void vibrateDevice(Context ctx, int patternId) {
        try {
            long[] pattern = getPatternArray(patternId);
            Vibrator vibrator = null;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
                VibratorManager vm = (VibratorManager) ctx.getSystemService(Context.VIBRATOR_MANAGER_SERVICE);
                if (vm != null) vibrator = vm.getDefaultVibrator();
            } else {
                vibrator = (Vibrator) ctx.getSystemService(Context.VIBRATOR_SERVICE);
            }
            if (vibrator == null || !vibrator.hasVibrator()) return;

            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                AudioAttributes attr = new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_NOTIFICATION_EVENT)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                        .build();
                vibrator.vibrate(VibrationEffect.createWaveform(pattern, -1), attr);
            } else {
                //noinspection deprecation
                vibrator.vibrate(pattern, -1);
            }
        } catch (Exception ignored) {}
    }

    private static Bitmap getLargeIcon(Context ctx) {
        try {
            return BitmapFactory.decodeResource(ctx.getResources(), R.drawable.app_logo);
        } catch (Exception e) {
            return null;
        }
    }

    private static PendingIntent makeOpenAppIntent(Context ctx, int reqCode, boolean openSettings) {
        Intent intent = new Intent(ctx, MainActivity.class);
        intent.setFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP | Intent.FLAG_ACTIVITY_CLEAR_TOP);
        intent.putExtra(AppConfig.EXTRA_STOP_ALARM, true);
        if (openSettings) {
            intent.putExtra(AppConfig.EXTRA_OPEN_SETTINGS, true);
        }
        int flags = PendingIntent.FLAG_UPDATE_CURRENT;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            flags |= PendingIntent.FLAG_IMMUTABLE;
        }
        return PendingIntent.getActivity(ctx, reqCode, intent, flags);
    }

    private static void addStopAlarmAction(Context ctx, Notification.Builder b, int reqCode) {
        Intent stopIntent = new Intent(ctx, NotificationActionReceiver.class);
        stopIntent.setAction(AppConfig.ACTION_STOP_ALARM);
        int flags = PendingIntent.FLAG_UPDATE_CURRENT;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            flags |= PendingIntent.FLAG_IMMUTABLE;
        }
        PendingIntent stopPi = PendingIntent.getBroadcast(ctx, reqCode, stopIntent, flags);
        Notification.Action stopAction = new Notification.Action.Builder(
                Icon.createWithResource(ctx, R.drawable.ic_stat_cbt), "Hentikan Alarm", stopPi).build();
        b.addAction(stopAction);
    }

    private static Notification.Builder baseBuilder(Context ctx, String channelId, String title, String body, int reqCode) {
        ensureChannels(ctx);
        Notification.Builder b = Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                ? new Notification.Builder(ctx, channelId)
                : new Notification.Builder(ctx);

        b.setSmallIcon(R.drawable.ic_stat_cbt)
                .setContentTitle(title)
                .setContentText(body)
                .setStyle(new Notification.BigTextStyle().bigText(body))
                .setAutoCancel(true)
                .setColor(Color.parseColor("#EA580C"))
                .setContentIntent(makeOpenAppIntent(ctx, reqCode, false));

        Bitmap large = getLargeIcon(ctx);
        if (large != null) b.setLargeIcon(large);

        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O) {
            //noinspection deprecation
            b.setPriority(Notification.PRIORITY_HIGH);
            //noinspection deprecation
            b.setSound(null);
        }
        return b;
    }

    private static void dispatch(Context ctx, int id, Notification notif) {
        try {
            NotificationManager nm = (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null) nm.notify(id, notif);
        } catch (SecurityException ignored) {
        } catch (Exception ignored) {}
    }

    public static void notifyViolation(Context ctx, int notifId, String title, String body,
                                       boolean shouldVibrate, int patternId,
                                       boolean shouldSound, int soundType,
                                       int durationSec, boolean useAlarmStream) {
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_VIOLATION, title, body, notifId);
        b.setColor(Color.parseColor("#DC2626"));
        if (shouldSound && soundType > 0) addStopAlarmAction(ctx, b, 3101);
        dispatch(ctx, notifId, b.build());
        if (shouldVibrate) vibrateDevice(ctx, patternId);
        if (shouldSound && soundType > 0) {
            AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_VIOLATION, durationSec, useAlarmStream);
        }
    }

    public static void notifyToken(Context ctx, String token, int rotateMinutes,
                                   boolean shouldVibrate, int patternId,
                                   boolean shouldSound, int soundType,
                                   int durationSec, boolean useAlarmStream) {
        String title = "Token Ujian Baru: " + token;
        String body = rotateMinutes > 0
                ? "Rotasi otomatis tiap " + rotateMinutes + " menit. Ketuk tombol Salin Token untuk membagikan."
                : "Token ujian diperbarui oleh Admin: " + token;

        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_TOKEN, title, body, AppConfig.NOTIF_TOKEN_ID);
        Intent copyIntent = new Intent(ctx, NotificationActionReceiver.class);
        copyIntent.setAction(AppConfig.ACTION_COPY_TOKEN);
        copyIntent.putExtra(AppConfig.EXTRA_TOKEN_VALUE, token);
        int flags = PendingIntent.FLAG_UPDATE_CURRENT;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            flags |= PendingIntent.FLAG_IMMUTABLE;
        }
        PendingIntent copyPi = PendingIntent.getBroadcast(ctx, 3001, copyIntent, flags);
        Notification.Action copyAction = new Notification.Action.Builder(
                Icon.createWithResource(ctx, R.drawable.ic_stat_cbt), "Salin Token", copyPi).build();
        b.addAction(copyAction);
        if (shouldSound && soundType > 0) addStopAlarmAction(ctx, b, 3102);

        dispatch(ctx, AppConfig.NOTIF_TOKEN_ID, b.build());
        if (shouldVibrate) vibrateDevice(ctx, patternId);
        if (shouldSound && soundType > 0) {
            AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_TOKEN, durationSec, useAlarmStream);
        }
    }

    public static void notifyExamStart(Context ctx, int notifId, String title, String body,
                                       boolean shouldVibrate, int patternId,
                                       boolean shouldSound, int soundType,
                                       int durationSec, boolean useAlarmStream) {
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_EXAM_START, title, body, notifId);
        b.setColor(Color.parseColor("#D97706"));
        if (shouldSound && soundType > 0) addStopAlarmAction(ctx, b, 3103);
        dispatch(ctx, notifId, b.build());
        if (shouldVibrate) vibrateDevice(ctx, patternId);
        if (shouldSound && soundType > 0) {
            AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_EXAM_START, durationSec, useAlarmStream);
        }
    }

    public static void notifyExamEnd(Context ctx, int notifId, String title, String body,
                                     boolean shouldVibrate, int patternId,
                                     boolean shouldSound, int soundType,
                                     int durationSec, boolean useAlarmStream) {
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_EXAM_END, title, body, notifId);
        b.setColor(Color.parseColor("#059669"));
        if (shouldSound && soundType > 0) addStopAlarmAction(ctx, b, 3104);
        dispatch(ctx, notifId, b.build());
        if (shouldVibrate) vibrateDevice(ctx, patternId);
        if (shouldSound && soundType > 0) {
            AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_EXAM_END, durationSec, useAlarmStream);
        }
    }

    public static void notifySwap(Context ctx, int count) {
        String title = "Permintaan Tukar Ruang Masuk";
        String body = "Ada " + count + " permintaan Tukar Ruang / Oper Tugas menunggu persetujuan Anda.";
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_SWAP, title, body, AppConfig.NOTIF_SWAP_ID);
        b.setColor(Color.parseColor("#2563EB"));
        dispatch(ctx, AppConfig.NOTIF_SWAP_ID, b.build());
        vibrateDevice(ctx, 1);
        AlarmSoundHelper.playWithPrefs(ctx, true, 3);
    }

    public static void notifyUpdateDownloaded(Context ctx, String msg) {
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_TOKEN, AppConfig.APP_NAME + " Diperbarui", msg, AppConfig.NOTIF_UPDATE_ID);
        dispatch(ctx, AppConfig.NOTIF_UPDATE_ID, b.build());
    }

    public static Notification buildServiceNotification(Context ctx, String statusText) {
        ensureChannels(ctx);
        Notification.Builder b = Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                ? new Notification.Builder(ctx, AppConfig.CHANNEL_SERVICE)
                : new Notification.Builder(ctx);

        Notification.Action settingsAction = new Notification.Action.Builder(
                Icon.createWithResource(ctx, R.drawable.ic_gear),
                "Pengaturan",
                makeOpenAppIntent(ctx, 1002, true)
        ).build();

        b.setSmallIcon(R.drawable.ic_stat_cbt)
                .setContentTitle(AppConfig.APP_NAME + " — Pemantauan Aktif")
                .setContentText(statusText)
                .setOngoing(true)
                .setOnlyAlertOnce(true)
                .setColor(Color.parseColor("#EA580C"))
                .setContentIntent(makeOpenAppIntent(ctx, 1001, false))
                .addAction(settingsAction);

        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O) {
            //noinspection deprecation
            b.setPriority(Notification.PRIORITY_LOW);
        }
        return b.build();
    }
}
)CBTGEN";

const char* TPL_LIVE_EVENT_ANALYZER_JAVA_P1 = R"CBTGEN(package {{PACKAGE_NAME}};

import android.content.Context;
import org.json.JSONArray;
import org.json.JSONObject;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.TimeZone;

/**
 * Mesin analisis payload /api/proctor/live yang dipakai bersama oleh:
 *  - WebView foreground bridge (respon < 1 detik), dan
 *  - ProctorMonitorService background polling.
 */
public class LiveEventAnalyzer {

    private static final Object LOCK = new Object();

    public static void analyze(Context ctx, String jsonPayload) {
        if (jsonPayload == null || jsonPayload.trim().isEmpty()) return;
        synchronized (LOCK) {
            try {
                JSONObject root = new JSONObject(jsonPayload);
                boolean changed = root.optBoolean("changed", true);
                PrefsManager prefs = new PrefsManager(ctx);

                checkTokenChange(ctx, prefs, root.optJSONObject("tokenInfo"));

                if (root.has("pendingSwapIncomingCount")) {
                    int swapCount = Math.max(0, root.optInt("pendingSwapIncomingCount", 0));
                    int lastSwap = prefs.getLastSwapIncomingCount();
                    if (prefs.isNotifSwapEnabled() && swapCount > lastSwap) {
                        NotificationHelper.notifySwap(ctx, swapCount);
                    }
                    prefs.setLastSwapIncomingCount(swapCount);
                }

                long nowMs = root.optLong("serverEpochMs", System.currentTimeMillis());

                if (changed) {
                    checkViolations(ctx, prefs, root.optJSONArray("sessions"));
                    checkUpcomingExams(ctx, prefs, root.optJSONObject("roomScope"),
                            root.optJSONArray("examsMeta"), nowMs);
                    checkExamEnded(ctx, prefs, root.optJSONObject("roomScope"),
                            root.optJSONArray("examsMeta"), root.optJSONArray("sessions"), nowMs);
                }
            } catch (Exception ignored) {}
        }
    }

    private static void checkTokenChange(Context ctx, PrefsManager prefs, JSONObject tokenInfo) {
        if (tokenInfo == null) return;
        String newTok = tokenInfo.optString("token", "").trim();
        int rotMin = tokenInfo.optInt("rotateMinutes", 0);
        if (newTok.isEmpty() || "------".equals(newTok)) return;

        String prevTok = prefs.getLastKnownToken();
        if (!prevTok.isEmpty() && !prevTok.equalsIgnoreCase(newTok)) {
            boolean soundOn = prefs.isNotifSoundEnabled() && prefs.isSoundTokenEnabled();
            int soundType = prefs.getTokenSoundType();
            int durSec = prefs.getAlarmDurationSec();
            boolean useAlarm = prefs.isAlarmUseAlarmStream();

            if (prefs.isNotifTokenEnabled()) {
                NotificationHelper.notifyToken(
                        ctx, newTok, rotMin,
                        prefs.isVibrateTokenEnabled(),
                        prefs.getTokenVibratePattern(),
                        soundOn, soundType, durSec, useAlarm
                );
            } else {
                if (prefs.isVibrateTokenEnabled()) {
                    NotificationHelper.vibrateDevice(ctx, prefs.getTokenVibratePattern());
                }
                if (soundOn && soundType > 0) {
                    AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_TOKEN, durSec, useAlarm);
                }
            }
        }
        if (!newTok.equalsIgnoreCase(prevTok)) {
            prefs.setLastKnownToken(newTok);
        }
    }

    private static void checkViolations(Context ctx, PrefsManager prefs, JSONArray sessions) {
        if (sessions == null) return;

        String rawViolMap = prefs.getNotifiedViolationsJson();
        boolean isFirstBaseline = (rawViolMap == null || rawViolMap.isEmpty());
        Map<String, Integer> violMap = loadIntMap(rawViolMap);
        Map<String, Boolean> suspMap = loadBoolMap(prefs.getNotifiedSuspendedJson());

        int threshold = prefs.getViolationThreshold();
        boolean notifOn = prefs.isNotifViolationEnabled();
        boolean vibOn = prefs.isVibrateViolationEnabled();
        boolean soundOn = prefs.isNotifSoundEnabled() && prefs.isSoundViolationEnabled();
        int soundType = prefs.getViolationSoundType();
        int durSec = prefs.getAlarmDurationSec();
        boolean useAlarm = prefs.isAlarmUseAlarmStream();
        boolean repeatOnInc = prefs.isRepeatOnViolationIncrease();
        boolean suspOn = prefs.isNotifSuspendedEnabled();
        int vibPat = prefs.getViolationVibratePattern();

        int baselineViolStudents = 0;
        String firstSampleName = "";
        int firedCount = 0;

        for (int i = 0; i < sessions.length(); i++) {
            JSONObject s = sessions.optJSONObject(i);
            if (s == null) continue;

            String nisn = s.optString("nisn", "");
            String nama = s.optString("nama", nisn.isEmpty() ? "Peserta" : nisn);
            String kelas = s.optString("kelas", "-");
            String mapel = s.optString("mapel", "-");
            String examId = s.optString("examId", "");
            String status = s.optString("status", "").toUpperCase(Locale.US);
            String lastLog = s.optString("lastLog", "-");
            int viol = s.optInt("violations", 0);

            String key = s.optString("key", "");
            if (key.isEmpty()) key = nisn + "_" + examId + "_" + mapel;

            Integer prevViolObj = violMap.get(key);
            int prevViol = prevViolObj != null ? prevViolObj : 0;
            boolean wasSusp = Boolean.TRUE.equals(suspMap.get(key));
            boolean isSusp = "SUSPENDED".equals(status);

            if (isFirstBaseline) {
                violMap.put(key, viol);
                suspMap.put(key, isSusp);
                if (viol >= threshold) {
                    baselineViolStudents++;
                    if (firstSampleName.isEmpty()) {
                        firstSampleName = nama + " (" + kelas + ", " + viol + "x)";
                    }
                }
                continue;
            }

            if (isSusp && !wasSusp && suspOn) {
                String title = "Siswa Terkunci Pelanggaran!";
                String body = nama + " (" + kelas + ") • " + mapel + " • " + viol + "x pelanggaran. Log: " + lastLog;
                boolean triggerAudioVib = (firedCount == 0);
                if (notifOn) {
                    NotificationHelper.notifyViolation(ctx, Math.abs(key.hashCode()) % 80000 + 5000,
                            title, body, vibOn && triggerAudioVib, vibPat,
                            soundOn && triggerAudioVib, soundType, durSec, useAlarm);
                } else if (triggerAudioVib) {
                    if (vibOn) NotificationHelper.vibrateDevice(ctx, vibPat);
                    if (soundOn && soundType > 0) {
                        AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_VIOLATION, durSec, useAlarm);
                    }
                }
                firedCount++;
            } else if (viol >= threshold) {
                boolean shouldAlert = repeatOnInc ? (viol > prevViol) : (prevViol < threshold);
                if (shouldAlert) {
                    String title = "Pelanggaran Terdeteksi (" + viol + "x)";
                    String body = nama + " (" + kelas + ") • " + mapel + "\nCatatan: " + lastLog;
                    boolean triggerAudioVib = (firedCount == 0);
                    if (notifOn) {
                        NotificationHelper.notifyViolation(ctx, Math.abs(key.hashCode()) % 80000 + 5000,
                                title, body, vibOn && triggerAudioVib, vibPat,
                                soundOn && triggerAudioVib, soundType, durSec, useAlarm);
                    } else if (triggerAudioVib) {
                        if (vibOn) NotificationHelper.vibrateDevice(ctx, vibPat);
                        if (soundOn && soundType > 0) {
                            AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_VIOLATION, durSec, useAlarm);
                        }
                    }
                    firedCount++;
                }
            }

            violMap.put(key, viol);
            suspMap.put(key, isSusp);
        }

        if (isFirstBaseline && baselineViolStudents > 0 && prefs.isAlertExistingOnLogin()) {
            String title = "Terdeteksi " + baselineViolStudents + " Siswa Melanggar (>=" + threshold + "x)";
            String body = baselineViolStudents == 1
                    ? firstSampleName + " tercatat melakukan pelanggaran."
                    : "Contoh: " + firstSampleName + " dan lainnya. Ketuk untuk memantau.";
            if (notifOn) {
                NotificationHelper.notifyViolation(ctx, 4999, title, body, vibOn, vibPat,
                        soundOn, soundType, durSec, useAlarm);
            } else {
                if (vibOn) NotificationHelper.vibrateDevice(ctx, vibPat);
                if (soundOn && soundType > 0) {
                    AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_VIOLATION, durSec, useAlarm);
                }
            }
        }

        trimIntMap(violMap, 400);
        trimBoolMap(suspMap, 400);
        prefs.setNotifiedViolationsJson(saveIntMap(violMap));
        prefs.setNotifiedSuspendedJson(saveBoolMap(suspMap));
    }
)CBTGEN";

const char* TPL_LIVE_EVENT_ANALYZER_JAVA_P2 = R"CBTGEN(
    private static void checkUpcomingExams(Context ctx, PrefsManager prefs,
                                           JSONObject roomScope, JSONArray examsMeta, long nowMs) {
        boolean soundOn = prefs.isNotifSoundEnabled() && prefs.isSoundExamStartEnabled();
        if (!prefs.isNotifExamStartEnabled() && !prefs.isVibrateExamStartEnabled() && !soundOn) return;

        int leadMin = prefs.getExamStartLeadMinutes();
        long leadSec = leadMin * 60L;
        boolean notifOn = prefs.isNotifExamStartEnabled();
        boolean vibOn = prefs.isVibrateExamStartEnabled();
        int soundType = prefs.getExamStartSoundType();
        int durSec = prefs.getAlarmDurationSec();
        boolean useAlarm = prefs.isAlarmUseAlarmStream();
        boolean nowOn = prefs.isNotifExamNowEnabled();
        int vibPat = prefs.getExamStartVibratePattern();

        Map<String, Boolean> notifiedMap = loadBoolMap(prefs.getNotifiedExamStartsJson());
        List<SlotCandidate> candidates = new ArrayList<>();
        Set<String> seenSlotKeys = new HashSet<>();

        if (roomScope != null) {
            JSONArray mySlots = roomScope.optJSONArray("myTodaySlots");
            if (mySlots != null) {
                for (int i = 0; i < mySlots.length(); i++) {
                    JSONObject sl = mySlots.optJSONObject(i);
                    if (sl == null) continue;
                    String state = sl.optString("slotState", "");
                    if ("ENDED".equalsIgnoreCase(state)) continue;
                    String id = sl.optString("id", "slot_" + i);
                    String tgl = sl.optString("tanggalUjian", roomScope.optString("todayYmd", ""));
                    String jamMulai = sl.optString("jamMulai", "");
                    String jamSelesai = sl.optString("jamSelesai", "");
                    String ruang = sl.optString("namaRuang", "Ruang Ujian");
                    String sesi = sl.optString("sesi", "Sesi");
                    String dedupKey = id + "|" + tgl + "|" + jamMulai;
                    if (!tgl.isEmpty() && !jamMulai.isEmpty() && seenSlotKeys.add(dedupKey)) {
                        candidates.add(new SlotCandidate(dedupKey, tgl, jamMulai,
                                ruang + " • " + sesi + " (" + jamMulai + "–" + jamSelesai + ")",
                                "Ujian Akan Dimulai"));
                    }
                }
            }

            JSONObject nextSlot = roomScope.optJSONObject("nextSlot");
            if (nextSlot != null) {
                String tgl = nextSlot.optString("tanggalUjian", roomScope.optString("todayYmd", ""));
                String jamMulai = nextSlot.optString("jamMulai", "");
                String jamSelesai = nextSlot.optString("jamSelesai", "");
                String ruang = nextSlot.optString("namaRuang", "Ruang Ujian");
                String sesi = nextSlot.optString("sesi", "Sesi");
                String dedupKey = "NEXT|" + ruang + "|" + tgl + "|" + jamMulai;
                if (!tgl.isEmpty() && !jamMulai.isEmpty() && seenSlotKeys.add(dedupKey)) {
                    candidates.add(new SlotCandidate(dedupKey, tgl, jamMulai,
                            ruang + " • " + sesi + " (" + jamMulai + "–" + jamSelesai + ")",
                            "Sesi Berikutnya Akan Dimulai"));
                }
            }
        }

        if (candidates.isEmpty() && examsMeta != null) {
            for (int i = 0; i < examsMeta.length(); i++) {
                JSONObject ex = examsMeta.optJSONObject(i);
                if (ex == null) continue;
                String id = ex.optString("id", "ex_" + i);
                String tgl = ex.optString("tanggalUjian", "").trim();
                String jamMulai = ex.optString("jamMulai", "").trim();
                String jamSelesai = ex.optString("jamSelesai", "").trim();
                String mapel = ex.optString("mapel", ex.optString("judul", "Ujian"));
                String sesi = ex.optString("sesi", "");
                if (tgl.isEmpty() || jamMulai.isEmpty()) continue;
                String dedupKey = "EX|" + id + "|" + tgl + "|" + jamMulai;
                if (seenSlotKeys.add(dedupKey)) {
                    String desc = mapel + (!sesi.isEmpty() ? " • " + sesi : "")
                            + " (" + jamMulai + (!jamSelesai.isEmpty() ? "–" + jamSelesai : "") + ")";
                    candidates.add(new SlotCandidate(dedupKey, tgl, jamMulai, desc, "Ujian Akan Dimulai"));
                }
            }
        }

        boolean changed = false;
        for (SlotCandidate c : candidates) {
            long startMs = parseWibDateTime(c.tanggalYmd, c.jamMulai);
            if (startMs <= 0) continue;
            long diffSec = (startMs - nowMs) / 1000L;

            String soonKey = "SOON|" + c.key + "|" + leadMin;
            if (diffSec > 0 && diffSec <= leadSec && !Boolean.TRUE.equals(notifiedMap.get(soonKey))) {
                long minsLeft = Math.max(1, (long) Math.ceil(diffSec / 60.0));
                String title = c.labelPrefix + " (" + minsLeft + " menit lagi)";
                String body = c.description + "\nSegera bersiap untuk membuka pemantauan ruang.";
                int nid = Math.abs(soonKey.hashCode()) % 50000 + 86000;
                if (notifOn) {
                    NotificationHelper.notifyExamStart(ctx, nid, title, body, vibOn, vibPat,
                            soundOn, soundType, durSec, useAlarm);
                } else {
                    if (vibOn) NotificationHelper.vibrateDevice(ctx, vibPat);
                    if (soundOn && soundType > 0) {
                        AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_EXAM_START, durSec, useAlarm);
                    }
                }
                notifiedMap.put(soonKey, true);
                changed = true;
            }

            String nowKey = "NOW|" + c.key;
            if (nowOn && diffSec <= 0 && diffSec >= -90 && !Boolean.TRUE.equals(notifiedMap.get(nowKey))) {
                String title = "Ujian Dimulai Sekarang!";
                String body = c.description + "\nWaktu ujian telah memasuki jam mulai.";
                int nid = Math.abs(nowKey.hashCode()) % 50000 + 86000;
                if (notifOn) {
                    NotificationHelper.notifyExamStart(ctx, nid, title, body, vibOn, vibPat,
                            soundOn, soundType, durSec, useAlarm);
                } else {
                    if (vibOn) NotificationHelper.vibrateDevice(ctx, vibPat);
                    if (soundOn && soundType > 0) {
                        AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_EXAM_START, durSec, useAlarm);
                    }
                }
                notifiedMap.put(nowKey, true);
                changed = true;
            }
        }

        if (changed) {
            trimBoolMap(notifiedMap, 120);
            prefs.setNotifiedExamStartsJson(saveBoolMap(notifiedMap));
        }
    }

    private static void checkExamEnded(Context ctx, PrefsManager prefs,
                                       JSONObject roomScope, JSONArray examsMeta,
                                       JSONArray sessions, long nowMs) {
        boolean notifOn = prefs.isNotifExamEndEnabled();
        boolean vibOn = prefs.isVibrateExamEndEnabled();
        boolean soundOn = prefs.isNotifSoundEnabled() && prefs.isSoundExamEndEnabled();
        if (!notifOn && !vibOn && !soundOn) return;

        int soundType = prefs.getExamEndSoundType();
        int durSec = prefs.getAlarmDurationSec();
        boolean useAlarm = prefs.isAlarmUseAlarmStream();
        int vibPat = prefs.getExamEndVibratePattern();

        Map<String, Boolean> notifiedEnds = loadBoolMap(prefs.getNotifiedExamEndsJson());
        boolean changed = false;
        boolean firedThisCycle = false;

        // 1. Cek jam selesai berdasarkan jadwal ruang / paket soal
        List<SlotCandidate> endCandidates = new ArrayList<>();
        Set<String> seenKeys = new HashSet<>();

        if (roomScope != null) {
            JSONArray mySlots = roomScope.optJSONArray("myTodaySlots");
            if (mySlots != null) {
                for (int i = 0; i < mySlots.length(); i++) {
                    JSONObject sl = mySlots.optJSONObject(i);
                    if (sl == null) continue;
                    String id = sl.optString("id", "slot_" + i);
                    String tgl = sl.optString("tanggalUjian", roomScope.optString("todayYmd", ""));
                    String jamMulai = sl.optString("jamMulai", "");
                    String jamSelesai = sl.optString("jamSelesai", "");
                    String ruang = sl.optString("namaRuang", "Ruang Ujian");
                    String sesi = sl.optString("sesi", "Sesi");
                    String dedupKey = id + "|" + tgl + "|" + jamSelesai;
                    if (!tgl.isEmpty() && !jamSelesai.isEmpty() && seenKeys.add(dedupKey)) {
                        endCandidates.add(new SlotCandidate(dedupKey, tgl, jamSelesai,
                                ruang + " • " + sesi + " (" + jamMulai + "–" + jamSelesai + ")",
                                "Waktu Ujian Selesai!"));
                    }
                }
            }
        }

        if (endCandidates.isEmpty() && examsMeta != null) {
            for (int i = 0; i < examsMeta.length(); i++) {
                JSONObject ex = examsMeta.optJSONObject(i);
                if (ex == null) continue;
                String id = ex.optString("id", "ex_" + i);
                String tgl = ex.optString("tanggalUjian", "").trim();
                String jamMulai = ex.optString("jamMulai", "").trim();
                String jamSelesai = ex.optString("jamSelesai", "").trim();
                String mapel = ex.optString("mapel", ex.optString("judul", "Ujian"));
                String sesi = ex.optString("sesi", "");
                if (tgl.isEmpty() || jamSelesai.isEmpty()) continue;
                String dedupKey = "EX|" + id + "|" + tgl + "|" + jamSelesai;
                if (seenKeys.add(dedupKey)) {
                    String desc = mapel + (!sesi.isEmpty() ? " • " + sesi : "")
                            + " (" + (!jamMulai.isEmpty() ? jamMulai + "–" : "") + jamSelesai + ")";
                    endCandidates.add(new SlotCandidate(dedupKey, tgl, jamSelesai, desc, "Waktu Ujian Selesai!"));
                }
            }
        }

        for (SlotCandidate c : endCandidates) {
            long endMs = parseWibDateTime(c.tanggalYmd, c.jamMulai);
            if (endMs <= 0) continue;
            long diffSec = (endMs - nowMs) / 1000L;
            String endKey = "END|" + c.key;
            if (diffSec <= 0 && diffSec >= -180 && !Boolean.TRUE.equals(notifiedEnds.get(endKey))) {
                String body = c.description + "\nSesi ujian telah berakhir. Silakan cek Daftar Hadir & cetak Berita Acara.";
                int nid = Math.abs(endKey.hashCode()) % 40000 + 140000;
                fireExamEndAlert(ctx, nid, c.labelPrefix, body, notifOn, vibOn && !firedThisCycle,
                        vibPat, soundOn && !firedThisCycle, soundType, durSec, useAlarm);
                notifiedEnds.put(endKey, true);
                changed = true;
                firedThisCycle = true;
            }
        }

        // 2. Cek transisi status tugas ruang dari ACTIVE -> ALL_DONE / WAITING_NEXT
        if (roomScope != null) {
            String curDuty = roomScope.optString("dutyStatus", "");
            String prevDuty = prefs.getLastDutyStatus();
            String curDesc = roomScope.optString("namaRuang", "") + " • " + roomScope.optString("sesi", "");
            if ("ACTIVE".equalsIgnoreCase(curDuty) && !curDesc.trim().equals("•")) {
                prefs.setLastActiveSlotDesc(curDesc);
            }
            if ("ACTIVE".equalsIgnoreCase(prevDuty)
                    && ("ALL_DONE".equalsIgnoreCase(curDuty) || "WAITING_NEXT".equalsIgnoreCase(curDuty))) {
                String lastDesc = prefs.getLastActiveSlotDesc();
                String tKey = "DUTY_DONE|" + roomScope.optString("todayYmd", "") + "|" + lastDesc;
                if (!Boolean.TRUE.equals(notifiedEnds.get(tKey))) {
                    String title = "ALL_DONE".equalsIgnoreCase(curDuty)
                            ? "Seluruh Sesi Ujian Hari Ini Selesai!"
                            : "Sesi Ujian Selesai!";
                    String body = (!lastDesc.isEmpty() ? lastDesc + "\n" : "")
                            + "Waktu mengawas sesi berakhir. Buka tab Berita Acara untuk menyimpan & mencetak PDF.";
                    int nid = Math.abs(tKey.hashCode()) % 40000 + 140000;
                    fireExamEndAlert(ctx, nid, title, body, notifOn, vibOn && !firedThisCycle,
                            vibPat, soundOn && !firedThisCycle, soundType, durSec, useAlarm);
                    notifiedEnds.put(tKey, true);
                    changed = true;
                    firedThisCycle = true;
                }
            }
            if (!curDuty.isEmpty()) {
                prefs.setLastDutyStatus(curDuty);
            }
        }

        // 3. Opsional: Cek ketika seluruh peserta di ruang telah berstatus SELESAI
        if (prefs.isNotifAllStudentsDoneEnabled() && sessions != null && sessions.length() > 0) {
            int incomplete = 0;
            int done = 0;
            for (int i = 0; i < sessions.length(); i++) {
                JSONObject s = sessions.optJSONObject(i);
                if (s == null) continue;
                String st = s.optString("status", "").toUpperCase(Locale.US);
                if ("SELESAI".equals(st)) {
                    done++;
                } else if ("UJIAN".equals(st) || "AWAY".equals(st)
                        || "SUSPENDED".equals(st) || "ALLOWED_RESUME".equals(st)) {
                    incomplete++;
                }
            }
            int prevIncomplete = prefs.getLastIncompleteCount();
            if (prevIncomplete > 0 && incomplete == 0 && done > 0) {
                String roomLbl = (roomScope != null && !roomScope.optString("namaRuang", "").isEmpty())
                        ? roomScope.optString("namaRuang", "") : "Ruang Ujian";
                String title = "Semua Peserta Selesai Ujian!";
                String body = roomLbl + ": Seluruh " + done + " peserta aktif telah menyelesaikan ujian.";
                fireExamEndAlert(ctx, 149999, title, body, notifOn, vibOn && !firedThisCycle,
                        vibPat, soundOn && !firedThisCycle, soundType, durSec, useAlarm);
            }
            prefs.setLastIncompleteCount(incomplete);
        }

        if (changed) {
            trimBoolMap(notifiedEnds, 120);
            prefs.setNotifiedExamEndsJson(saveBoolMap(notifiedEnds));
        }
    }

    private static void fireExamEndAlert(Context ctx, int nid, String title, String body,
                                         boolean notifOn, boolean vibOn, int vibPat,
                                         boolean soundOn, int soundType, int durSec, boolean useAlarm) {
        if (notifOn) {
            NotificationHelper.notifyExamEnd(ctx, nid, title, body, vibOn, vibPat,
                    soundOn, soundType, durSec, useAlarm);
        } else {
            if (vibOn) NotificationHelper.vibrateDevice(ctx, vibPat);
            if (soundOn && soundType > 0) {
                AlarmSoundHelper.play(ctx, soundType, AppConfig.EVENT_EXAM_END, durSec, useAlarm);
            }
        }
    }

    private static class SlotCandidate {
        final String key, tanggalYmd, jamMulai, description, labelPrefix;
        SlotCandidate(String key, String tanggalYmd, String jamMulai, String description, String labelPrefix) {
            this.key = key;
            this.tanggalYmd = tanggalYmd;
            this.jamMulai = jamMulai;
            this.description = description;
            this.labelPrefix = labelPrefix;
        }
    }

    private static long parseWibDateTime(String ymd, String hhmm) {
        try {
            String cleanTime = hhmm.trim();
            if (cleanTime.length() > 5) cleanTime = cleanTime.substring(0, 5);
            SimpleDateFormat sdf = new SimpleDateFormat("yyyy-MM-dd HH:mm", Locale.US);
            sdf.setTimeZone(TimeZone.getTimeZone("Asia/Jakarta"));
            Date d = sdf.parse(ymd.trim() + " " + cleanTime);
            return d != null ? d.getTime() : -1L;
        } catch (Exception e) {
            return -1L;
        }
    }

    private static Map<String, Integer> loadIntMap(String json) {
        Map<String, Integer> m = new HashMap<>();
        if (json == null || json.isEmpty()) return m;
        try {
            JSONObject obj = new JSONObject(json);
            Iterator<String> it = obj.keys();
            while (it.hasNext()) {
                String k = it.next();
                m.put(k, obj.optInt(k, 0));
            }
        } catch (Exception ignored) {}
        return m;
    }

    private static String saveIntMap(Map<String, Integer> m) {
        JSONObject obj = new JSONObject();
        try {
            for (Map.Entry<String, Integer> e : m.entrySet()) {
                obj.put(e.getKey(), e.getValue());
            }
        } catch (Exception ignored) {}
        return obj.toString();
    }

    private static Map<String, Boolean> loadBoolMap(String json) {
        Map<String, Boolean> m = new HashMap<>();
        if (json == null || json.isEmpty()) return m;
        try {
            JSONObject obj = new JSONObject(json);
            Iterator<String> it = obj.keys();
            while (it.hasNext()) {
                String k = it.next();
                m.put(k, obj.optBoolean(k, false));
            }
        } catch (Exception ignored) {}
        return m;
    }

    private static String saveBoolMap(Map<String, Boolean> m) {
        JSONObject obj = new JSONObject();
        try {
            for (Map.Entry<String, Boolean> e : m.entrySet()) {
                obj.put(e.getKey(), e.getValue());
            }
        } catch (Exception ignored) {}
        return obj.toString();
    }

    private static void trimIntMap(Map<String, Integer> m, int maxSize) {
        if (m.size() <= maxSize) return;
        Iterator<String> it = m.keySet().iterator();
        while (m.size() > maxSize && it.hasNext()) {
            it.next();
            it.remove();
        }
    }

    private static void trimBoolMap(Map<String, Boolean> m, int maxSize) {
        if (m.size() <= maxSize) return;
        Iterator<String> it = m.keySet().iterator();
        while (m.size() > maxSize && it.hasNext()) {
            it.next();
            it.remove();
        }
    }
}
)CBTGEN";

std::string getLiveEventAnalyzerJava() {
    return std::string(TPL_LIVE_EVENT_ANALYZER_JAVA_P1) + TPL_LIVE_EVENT_ANALYZER_JAVA_P2;
}

const char* TPL_MONITOR_SERVICE_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.app.Notification;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.ScheduledFuture;
import java.util.concurrent.TimeUnit;

/**
 * Foreground Service untuk memantau pelanggaran, token baru, jadwal ujian,
 * dan auto-update pengawas.html meski aplikasi diminimize atau layar mati.
 */
public class ProctorMonitorService extends Service {

    private ScheduledExecutorService scheduler;
    private ScheduledFuture<?> pollTask;
    private ScheduledFuture<?> updateTask;

    public static void startOrReload(Context ctx) {
        PrefsManager prefs = new PrefsManager(ctx);
        if (!prefs.isBgServiceEnabled() || prefs.getSessionToken().isEmpty()) {
            stop(ctx);
            return;
        }
        Intent intent = new Intent(ctx, ProctorMonitorService.class);
        intent.setAction(AppConfig.ACTION_RELOAD_SETTINGS);
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                ctx.startForegroundService(intent);
            } else {
                ctx.startService(intent);
            }
        } catch (Exception ignored) {}
    }

    public static void stop(Context ctx) {
        try {
            ctx.stopService(new Intent(ctx, ProctorMonitorService.class));
        } catch (Exception ignored) {}
    }

    @Override
    public void onCreate() {
        super.onCreate();
        scheduler = Executors.newSingleThreadScheduledExecutor();
        promoteForeground("Menghubungkan ke server...");
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        PrefsManager prefs = new PrefsManager(this);
        if (!prefs.isBgServiceEnabled() || prefs.getSessionToken().isEmpty()) {
            stopSelf();
            return START_NOT_STICKY;
        }
        promoteForeground("Memantau tiap " + prefs.getPollIntervalSec() + " dtk");
        restartSchedules();
        return START_STICKY;
    }

    private void promoteForeground(String statusText) {
        try {
            Notification notif = NotificationHelper.buildServiceNotification(this, statusText);
            if (Build.VERSION.SDK_INT >= 34) {
                startForeground(AppConfig.NOTIF_SERVICE_ID, notif, ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC);
            } else {
                startForeground(AppConfig.NOTIF_SERVICE_ID, notif);
            }
        } catch (Exception ignored) {}
    }

    private void updateServiceText(String statusText) {
        try {
            NotificationManager nm = (NotificationManager) getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null) {
                nm.notify(AppConfig.NOTIF_SERVICE_ID, NotificationHelper.buildServiceNotification(this, statusText));
            }
        } catch (Exception ignored) {}
    }

    private synchronized void restartSchedules() {
        if (scheduler == null || scheduler.isShutdown()) {
            scheduler = Executors.newSingleThreadScheduledExecutor();
        }
        if (pollTask != null) pollTask.cancel(false);
        if (updateTask != null) updateTask.cancel(false);

        int interval = new PrefsManager(this).getPollIntervalSec();
        pollTask = scheduler.scheduleWithFixedDelay(this::pollServerOnce, 2, interval, TimeUnit.SECONDS);
        updateTask = scheduler.scheduleWithFixedDelay(this::checkHtmlUpdateSilently, 10, 10, TimeUnit.MINUTES);
    }

    private void pollServerOnce() {
        PrefsManager prefs = new PrefsManager(this);
        String token = prefs.getSessionToken();
        if (token.isEmpty() || !prefs.isBgServiceEnabled()) {
            stopSelf();
            return;
        }

        HttpURLConnection conn = null;
        try {
            String userEnc = URLEncoder.encode(prefs.getSessionUsername(), "UTF-8");
            String urlStr = AppConfig.apiUrl(prefs.getServerUrl(), "/api/proctor/live?username=" + userEnc);
            conn = (HttpURLConnection) new URL(urlStr).openConnection();
            conn.setRequestMethod("GET");
            conn.setConnectTimeout(5000);
            conn.setReadTimeout(7000);
            conn.setUseCaches(false);
            conn.setRequestProperty("X-ExamBrow-Auth", token);

            int code = conn.getResponseCode();
            if (code == HttpURLConnection.HTTP_UNAUTHORIZED) {
                prefs.clearSession();
                updateServiceText("Sesi berakhir — ketuk untuk login ulang");
                Intent exp = new Intent(AppConfig.ACTION_SESSION_EXPIRED);
                exp.setPackage(getPackageName());
                sendBroadcast(exp);
                stopSelf();
                return;
            }
            if (code != HttpURLConnection.HTTP_OK) {
                updateServiceText("Server sibuk (HTTP " + code + ")");
                return;
            }

            StringBuilder sb = new StringBuilder();
            try (BufferedReader br = new BufferedReader(
                    new InputStreamReader(conn.getInputStream(), StandardCharsets.UTF_8))) {
                String line;
                while ((line = br.readLine()) != null) sb.append(line);
            }

            String payload = sb.toString();
            OfflineDataStore.saveApiSnapshot(this, "/api/proctor/live", payload);
            if (OfflineDataStore.getPendingCount(this) > 0) {
                OfflineDataStore.flushPendingQueue(this);
            }
            LiveEventAnalyzer.analyze(this, payload);
            String hhmm = new SimpleDateFormat("HH:mm:ss", Locale.US).format(new Date());
            updateServiceText("Aktif memantau • Sinkron " + hhmm);
        } catch (Exception e) {
            updateServiceText("Menunggu koneksi ke server...");
        } finally {
            if (conn != null) conn.disconnect();
        }
    }

    private void checkHtmlUpdateSilently() {
        PrefsManager prefs = new PrefsManager(this);
        if (!prefs.isAutoUpdateHtml()) return;
        WebCacheManager.UpdateResult res = WebCacheManager.checkAndUpdateFromServer(this, false);
        if (res.status == WebCacheManager.UpdateStatus.UPDATED) {
            NotificationHelper.notifyUpdateDownloaded(this,
                    "Versi terbaru pengawas.html telah tersimpan. Buka ulang aplikasi untuk menerapkan.");
        }
    }

    @Override
    public void onDestroy() {
        if (pollTask != null) pollTask.cancel(true);
        if (updateTask != null) updateTask.cancel(true);
        if (scheduler != null) scheduler.shutdownNow();
        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
)CBTGEN";

const char* TPL_RECEIVERS_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.content.BroadcastReceiver;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.widget.Toast;

/**
 * Menangani tombol aksi cepat "Salin Token" dan "Hentikan Alarm" dari notifikasi ponsel.
 */
public class NotificationActionReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null) return;
        String action = intent.getAction();
        if (AppConfig.ACTION_STOP_ALARM.equals(action)) {
            AlarmSoundHelper.stopCurrentAlarm();
            Toast.makeText(context, "Alarm peringatan dihentikan.", Toast.LENGTH_SHORT).show();
        } else if (AppConfig.ACTION_COPY_TOKEN.equals(action)) {
            AlarmSoundHelper.stopCurrentAlarm();
            String token = intent.getStringExtra(AppConfig.EXTRA_TOKEN_VALUE);
            if (token != null && !token.isEmpty()) {
                ClipboardManager cm = (ClipboardManager) context.getSystemService(Context.CLIPBOARD_SERVICE);
                if (cm != null) {
                    cm.setPrimaryClip(ClipData.newPlainText("Token Ujian", token));
                }
                Toast.makeText(context, "Token ujian disalin: " + token, Toast.LENGTH_SHORT).show();
            }
        }
    }
}
)CBTGEN";

const char* TPL_BOOT_RECEIVER_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

/**
 * Mengaktifkan ulang pemantauan latar belakang jika ponsel di-restart
 * saat pengawas masih login.
 */
public class BootReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null) return;
        if (Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())) {
            ProctorMonitorService.startOrReload(context);
        }
    }
}
)CBTGEN";

const char* TPL_SETTINGS_DIALOG_JAVA_P1 = R"CBTGEN(package {{PACKAGE_NAME}};

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.text.InputType;
import android.util.TypedValue;
import android.view.ViewGroup;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;
import android.widget.Toast;

/**
 * Dialog pengaturan native lengkap bertema oranye CBT-Pengawas.
 */
public class SettingsDialogHelper {

    public interface Callbacks {
        void onSettingsSaved();
        void onRequestTestConnection();
        void onRequestCheckUpdate();
        void onRequestManualUploadHtml();
        void onRequestResetAssetHtml();
        void onRequestReloadWebView();
        void onRequestPickCustomSound(String eventKey, String eventLabel);
        void onRequestSyncOfflineNow();
        void onRequestClearOfflineData();
    }

    private static int dp(Activity act, int v) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, v, act.getResources().getDisplayMetrics()));
    }

    private static GradientDrawable roundedCard(int bgColor, int strokeColor, int radiusPx) {
        GradientDrawable gd = new GradientDrawable();
        gd.setColor(bgColor);
        gd.setCornerRadius(radiusPx);
        if (strokeColor != Color.TRANSPARENT) {
            gd.setStroke(2, strokeColor);
        }
        return gd;
    }

    private static LinearLayout makeCard(Activity act, String title) {
        LinearLayout card = new LinearLayout(act);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(roundedCard(Color.WHITE, Color.parseColor("#FED7AA"), dp(act, 14)));
        int p = dp(act, 14);
        card.setPadding(p, p, p, p);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(act, 12);
        card.setLayoutParams(lp);

        TextView tv = new TextView(act);
        tv.setText(title);
        tv.setTextColor(Color.parseColor("#C2410C"));
        tv.setTextSize(14f);
        tv.setTypeface(null, Typeface.BOLD);
        tv.setPadding(0, 0, 0, dp(act, 8));
        card.addView(tv);
        return card;
    }

    private static CheckBox makeCheck(Activity act, String label, boolean checked) {
        CheckBox cb = new CheckBox(act);
        cb.setText(label);
        cb.setChecked(checked);
        cb.setTextSize(13f);
        cb.setTextColor(Color.parseColor("#0F172A"));
        cb.setPadding(dp(act, 4), dp(act, 4), dp(act, 4), dp(act, 4));
        return cb;
    }

    private static TextView makeLabel(Activity act, String text) {
        TextView tv = new TextView(act);
        tv.setText(text);
        tv.setTextSize(12f);
        tv.setTypeface(null, Typeface.BOLD);
        tv.setTextColor(Color.parseColor("#475569"));
        tv.setPadding(0, dp(act, 6), 0, dp(act, 3));
        return tv;
    }

    private static EditText makeNumberInput(Activity act, int val) {
        EditText et = new EditText(act);
        et.setInputType(InputType.TYPE_CLASS_NUMBER);
        et.setText(String.valueOf(val));
        et.setTextSize(13.5f);
        et.setTextColor(Color.parseColor("#0F172A"));
        et.setBackground(roundedCard(Color.parseColor("#F8FAFC"), Color.parseColor("#CBD5E1"), dp(act, 8)));
        et.setPadding(dp(act, 10), dp(act, 7), dp(act, 10), dp(act, 7));
        return et;
    }

    private static Spinner makePatternSpinner(Activity act, int selectedIdx) {
        Spinner sp = new Spinner(act);
        ArrayAdapter<String> ad = new ArrayAdapter<>(act,
                android.R.layout.simple_spinner_dropdown_item, NotificationHelper.PATTERN_LABELS);
        sp.setAdapter(ad);
        int idx = Math.max(0, Math.min(NotificationHelper.PATTERN_LABELS.length - 1, selectedIdx));
        sp.setSelection(idx);
        return sp;
    }

    private static Spinner makeSoundSpinner(Activity act, int selectedIdx) {
        Spinner sp = new Spinner(act);
        ArrayAdapter<String> ad = new ArrayAdapter<>(act,
                android.R.layout.simple_spinner_dropdown_item, AlarmSoundHelper.SOUND_LABELS);
        sp.setAdapter(ad);
        int idx = Math.max(0, Math.min(AlarmSoundHelper.SOUND_LABELS.length - 1, selectedIdx));
        sp.setSelection(idx);
        return sp;
    }

    private static Button makeSmallButton(Activity act, String text, int bgColor, int txtColor) {
        Button b = new Button(act);
        b.setText(text);
        b.setAllCaps(false);
        b.setTextSize(12f);
        b.setTypeface(null, Typeface.BOLD);
        b.setTextColor(txtColor);
        b.setBackground(roundedCard(bgColor, Color.TRANSPARENT, dp(act, 9)));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = dp(act, 7);
        b.setLayoutParams(lp);
        b.setPadding(dp(act, 10), dp(act, 7), dp(act, 10), dp(act, 7));
        b.setMinimumHeight(dp(act, 36));
        return b;
    }

    private static int parseIntSafe(String s, int fallback, int min, int max) {
        try {
            int v = Integer.parseInt(s.trim());
            return Math.max(min, Math.min(max, v));
        } catch (Exception e) {
            return fallback;
        }
    }

    public static void show(Activity act, Callbacks cb) {
        PrefsManager prefs = new PrefsManager(act);

        ScrollView scroll = new ScrollView(act);
        scroll.setBackgroundColor(Color.parseColor("#FFF7ED"));

        LinearLayout root = new LinearLayout(act);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = dp(act, 14);
        root.setPadding(pad, pad, pad, pad);
        scroll.addView(root);

        TextView hdrSub = new TextView(act);
        hdrSub.setText("Atur notifikasi, getar perangkat, alarm custom Android, pengingat ujian mulai/selesai, dan penyimpanan offline.");
        hdrSub.setTextSize(12.5f);
        hdrSub.setTextColor(Color.parseColor("#475569"));
        hdrSub.setPadding(0, 0, 0, dp(act, 10));
        root.addView(hdrSub);

        // Input global suara/alarm dibuat lebih dulu agar tombol Tes di semua kartu memakai nilai terbaru
        CheckBox cbSound = makeCheck(act, "Aktifkan Suara / Alarm Global (Master)", prefs.isNotifSoundEnabled());
        CheckBox cbAlarmStream = makeCheck(act, "Gunakan Kanal Volume Alarm (tetap keras walau notif pelan)", prefs.isAlarmUseAlarmStream());
        EditText etAlarmDur = makeNumberInput(act, prefs.getAlarmDurationSec());

        // ---- KARTU 1: PELANGGARAN ----
        LinearLayout cardViol = makeCard(act, "1. Notifikasi, Getar & Alarm Pelanggaran");
        CheckBox cbViolNotif = makeCheck(act, "Aktifkan Notifikasi Pelanggaran", prefs.isNotifViolationEnabled());
        CheckBox cbViolVib = makeCheck(act, "Aktifkan Getar Perangkat", prefs.isVibrateViolationEnabled());
        CheckBox cbViolSound = makeCheck(act, "Aktifkan Suara / Alarm Pelanggaran", prefs.isSoundViolationEnabled());
        CheckBox cbViolRepeat = makeCheck(act, "Ulangi notif tiap jumlah pelanggaran bertambah", prefs.isRepeatOnViolationIncrease());
        CheckBox cbSusp = makeCheck(act, "Notifikasi darurat jika siswa terkunci (Suspended)", prefs.isNotifSuspendedEnabled());
        CheckBox cbExisting = makeCheck(act, "Ringkas pelanggaran lama saat pertama login", prefs.isAlertExistingOnLogin());
        EditText etViolThreshold = makeNumberInput(act, prefs.getViolationThreshold());
        Spinner spViolPat = makePatternSpinner(act, prefs.getViolationVibratePattern());
        Spinner spViolSound = makeSoundSpinner(act, prefs.getViolationSoundType());
        TextView tvViolCustom = makeLabel(act, "Audio Custom: " + AlarmSoundHelper.getCustomSoundLabel(act, AppConfig.EVENT_VIOLATION));
        Button btnPickViolSound = makeSmallButton(act, "Pilih Audio Custom Android (Pelanggaran)",
                Color.parseColor("#FFF1F2"), Color.parseColor("#9F1239"));
        Button btnTestViol = makeSmallButton(act, "Tes Notif, Getar & Alarm Pelanggaran",
                Color.parseColor("#FEE2E2"), Color.parseColor("#B91C1C"));
        btnTestViol.setOnClickListener(v -> {
            int dur = parseIntSafe(etAlarmDur.getText().toString(), 5, 2, 30);
            NotificationHelper.notifyViolation(act, 9101,
                    "Tes Pelanggaran (" + parseIntSafe(etViolThreshold.getText().toString(), 1, 1, 10) + "x)",
                    "Contoh siswa XII IPA 1 • Matematika • Log: Keluar dari Web",
                    cbViolVib.isChecked(), spViolPat.getSelectedItemPosition(),
                    cbSound.isChecked() && cbViolSound.isChecked(), spViolSound.getSelectedItemPosition(),
                    dur, cbAlarmStream.isChecked());
            Toast.makeText(act, "Tes peringatan pelanggaran dijalankan!", Toast.LENGTH_SHORT).show();
        });
        cardViol.addView(cbViolNotif);
        cardViol.addView(cbViolVib);
        cardViol.addView(cbViolSound);
        cardViol.addView(cbViolRepeat);
        cardViol.addView(cbSusp);
        cardViol.addView(cbExisting);
        cardViol.addView(makeLabel(act, "Minimal Jumlah Pelanggaran (default: 1x):"));
        cardViol.addView(etViolThreshold);
        cardViol.addView(makeLabel(act, "Pola Getar Pelanggaran:"));
        cardViol.addView(spViolPat);
        cardViol.addView(makeLabel(act, "Jenis Suara / Alarm Pelanggaran:"));
        cardViol.addView(spViolSound);
        cardViol.addView(tvViolCustom);
        cardViol.addView(btnPickViolSound);
        cardViol.addView(btnTestViol);
        root.addView(cardViol);

        // ---- KARTU 2: TOKEN BARU ----
        LinearLayout cardTok = makeCard(act, "2. Notifikasi, Getar & Suara Token Baru");
        CheckBox cbTokNotif = makeCheck(act, "Aktifkan Notifikasi Saat Token Baru Muncul", prefs.isNotifTokenEnabled());
        CheckBox cbTokVib = makeCheck(act, "Aktifkan Getar Saat Token Berganti", prefs.isVibrateTokenEnabled());
        CheckBox cbTokSound = makeCheck(act, "Aktifkan Suara / Alarm Token Baru", prefs.isSoundTokenEnabled());
        Spinner spTokPat = makePatternSpinner(act, prefs.getTokenVibratePattern());
        Spinner spTokSound = makeSoundSpinner(act, prefs.getTokenSoundType());
        TextView tvTokCustom = makeLabel(act, "Audio Custom: " + AlarmSoundHelper.getCustomSoundLabel(act, AppConfig.EVENT_TOKEN));
        Button btnPickTokSound = makeSmallButton(act, "Pilih Audio Custom Android (Token Baru)",
                Color.parseColor("#FFF7ED"), Color.parseColor("#9A3412"));
        Button btnTestTok = makeSmallButton(act, "Tes Notif, Getar & Suara Token Baru",
                Color.parseColor("#FFEDD5"), Color.parseColor("#C2410C"));
        btnTestTok.setOnClickListener(v -> {
            int dur = parseIntSafe(etAlarmDur.getText().toString(), 5, 2, 30);
            NotificationHelper.notifyToken(act, "EXB999", 15,
                    cbTokVib.isChecked(), spTokPat.getSelectedItemPosition(),
                    cbSound.isChecked() && cbTokSound.isChecked(), spTokSound.getSelectedItemPosition(),
                    dur, cbAlarmStream.isChecked());
            Toast.makeText(act, "Tes token baru dijalankan!", Toast.LENGTH_SHORT).show();
        });
        cardTok.addView(cbTokNotif);
        cardTok.addView(cbTokVib);
        cardTok.addView(cbTokSound);
        cardTok.addView(makeLabel(act, "Pola Getar Token:"));
        cardTok.addView(spTokPat);
        cardTok.addView(makeLabel(act, "Jenis Suara / Alarm Token:"));
        cardTok.addView(spTokSound);
        cardTok.addView(tvTokCustom);
        cardTok.addView(btnPickTokSound);
        cardTok.addView(btnTestTok);
        root.addView(cardTok);
)CBTGEN";

const char* TPL_SETTINGS_DIALOG_JAVA_P2 = R"CBTGEN(
        // ---- KARTU 3: UJIAN AKAN DIMULAI ----
        LinearLayout cardStart = makeCard(act, "3. Pengingat & Alarm Ujian Akan Dimulai");
        CheckBox cbStartNotif = makeCheck(act, "Aktifkan Notifikasi Ujian Akan Mulai", prefs.isNotifExamStartEnabled());
        CheckBox cbStartVib = makeCheck(act, "Aktifkan Getar Pengingat Ujian", prefs.isVibrateExamStartEnabled());
        CheckBox cbStartSound = makeCheck(act, "Aktifkan Suara / Alarm Ujian Akan Mulai", prefs.isSoundExamStartEnabled());
        CheckBox cbStartNow = makeCheck(act, "Notifikasi & alarm tepat saat jam mulai tiba", prefs.isNotifExamNowEnabled());
        EditText etLeadMin = makeNumberInput(act, prefs.getExamStartLeadMinutes());
        Spinner spStartPat = makePatternSpinner(act, prefs.getExamStartVibratePattern());
        Spinner spStartSound = makeSoundSpinner(act, prefs.getExamStartSoundType());
        TextView tvStartCustom = makeLabel(act, "Audio Custom: " + AlarmSoundHelper.getCustomSoundLabel(act, AppConfig.EVENT_EXAM_START));
        Button btnPickStartSound = makeSmallButton(act, "Pilih Audio Custom Android (Ujian Mulai)",
                Color.parseColor("#FFFBEB"), Color.parseColor("#92400E"));
        Button btnTestStart = makeSmallButton(act, "Tes Notif, Getar & Alarm Ujian Mulai",
                Color.parseColor("#FEF3C7"), Color.parseColor("#92400E"));
        btnTestStart.setOnClickListener(v -> {
            int m = parseIntSafe(etLeadMin.getText().toString(), 10, 1, 120);
            int dur = parseIntSafe(etAlarmDur.getText().toString(), 5, 2, 30);
            NotificationHelper.notifyExamStart(act, 9103,
                    "Ujian Akan Dimulai (" + m + " menit lagi)",
                    "Ruang 01 • Sesi 1 (07:30–09:00) • Segera bersiap memantau.",
                    cbStartVib.isChecked(), spStartPat.getSelectedItemPosition(),
                    cbSound.isChecked() && cbStartSound.isChecked(), spStartSound.getSelectedItemPosition(),
                    dur, cbAlarmStream.isChecked());
            Toast.makeText(act, "Tes pengingat ujian mulai dijalankan!", Toast.LENGTH_SHORT).show();
        });
        cardStart.addView(cbStartNotif);
        cardStart.addView(cbStartVib);
        cardStart.addView(cbStartSound);
        cardStart.addView(cbStartNow);
        cardStart.addView(makeLabel(act, "Ingatkan Berapa Menit Sebelum Mulai (1–120):"));
        cardStart.addView(etLeadMin);
        cardStart.addView(makeLabel(act, "Pola Getar Pengingat:"));
        cardStart.addView(spStartPat);
        cardStart.addView(makeLabel(act, "Jenis Suara / Alarm Ujian Mulai:"));
        cardStart.addView(spStartSound);
        cardStart.addView(tvStartCustom);
        cardStart.addView(btnPickStartSound);
        cardStart.addView(btnTestStart);
        root.addView(cardStart);

        // ---- KARTU 4: UJIAN SELESAI ----
        LinearLayout cardEnd = makeCard(act, "4. Notifikasi, Getar & Alarm Ujian Selesai");
        CheckBox cbEndNotif = makeCheck(act, "Aktifkan Notifikasi Saat Ujian Selesai", prefs.isNotifExamEndEnabled());
        CheckBox cbEndVib = makeCheck(act, "Aktifkan Getar Saat Ujian Selesai", prefs.isVibrateExamEndEnabled());
        CheckBox cbEndSound = makeCheck(act, "Aktifkan Suara / Alarm Ujian Selesai", prefs.isSoundExamEndEnabled());
        CheckBox cbAllDone = makeCheck(act, "Notifikasi juga saat semua peserta ruang selesai", prefs.isNotifAllStudentsDoneEnabled());
        Spinner spEndPat = makePatternSpinner(act, prefs.getExamEndVibratePattern());
        Spinner spEndSound = makeSoundSpinner(act, prefs.getExamEndSoundType());
        TextView tvEndCustom = makeLabel(act, "Audio Custom: " + AlarmSoundHelper.getCustomSoundLabel(act, AppConfig.EVENT_EXAM_END));
        Button btnPickEndSound = makeSmallButton(act, "Pilih Audio Custom Android (Ujian Selesai)",
                Color.parseColor("#ECFDF5"), Color.parseColor("#065F46"));
        Button btnTestEnd = makeSmallButton(act, "Tes Notif, Getar & Alarm Ujian Selesai",
                Color.parseColor("#D1FAE5"), Color.parseColor("#047857"));
        btnTestEnd.setOnClickListener(v -> {
            int dur = parseIntSafe(etAlarmDur.getText().toString(), 5, 2, 30);
            NotificationHelper.notifyExamEnd(act, 9104,
                    "Waktu Ujian Selesai!",
                    "Ruang 01 • Sesi 1 (07:30–09:00) telah berakhir. Silakan cek Daftar Hadir & Berita Acara.",
                    cbEndVib.isChecked(), spEndPat.getSelectedItemPosition(),
                    cbSound.isChecked() && cbEndSound.isChecked(), spEndSound.getSelectedItemPosition(),
                    dur, cbAlarmStream.isChecked());
            Toast.makeText(act, "Tes peringatan ujian selesai dijalankan!", Toast.LENGTH_SHORT).show();
        });
        cardEnd.addView(cbEndNotif);
        cardEnd.addView(cbEndVib);
        cardEnd.addView(cbEndSound);
        cardEnd.addView(cbAllDone);
        cardEnd.addView(makeLabel(act, "Pola Getar Ujian Selesai:"));
        cardEnd.addView(spEndPat);
        cardEnd.addView(makeLabel(act, "Jenis Suara / Alarm Ujian Selesai:"));
        cardEnd.addView(spEndSound);
        cardEnd.addView(tvEndCustom);
        cardEnd.addView(btnPickEndSound);
        cardEnd.addView(btnTestEnd);
        root.addView(cardEnd);
)CBTGEN";

const char* TPL_SETTINGS_DIALOG_JAVA_P3 = R"CBTGEN(
        // ---- KARTU 5: MASTER ALARM & PEMANTAUAN ----
        LinearLayout cardGen = makeCard(act, "5. Master Alarm, Pemantauan & Tampilan");
        CheckBox cbBg = makeCheck(act, "Pantau terus di latar belakang (walau diminimize)", prefs.isBgServiceEnabled());
        CheckBox cbSwap = makeCheck(act, "Notifikasi Permintaan Tukar Ruang / Oper Tugas", prefs.isNotifSwapEnabled());
        CheckBox cbFloat = makeCheck(act, "Tampilkan tombol gear mengambang di layar", prefs.isShowFloatingSettingsBtn());
        EditText etInterval = makeNumberInput(act, prefs.getPollIntervalSec());
        Button btnStopAlarm = makeSmallButton(act, "Hentikan Alarm yang Sedang Berbunyi",
                Color.parseColor("#E2E8F0"), Color.parseColor("#0F172A"));
        btnStopAlarm.setOnClickListener(v -> {
            AlarmSoundHelper.stopCurrentAlarm();
            Toast.makeText(act, "Alarm dihentikan.", Toast.LENGTH_SHORT).show();
        });
        cardGen.addView(cbSound);
        cardGen.addView(cbAlarmStream);
        cardGen.addView(makeLabel(act, "Durasi Maksimal Alarm Berbunyi (2–30 detik):"));
        cardGen.addView(etAlarmDur);
        cardGen.addView(btnStopAlarm);
        cardGen.addView(cbBg);
        cardGen.addView(cbSwap);
        cardGen.addView(cbFloat);
        cardGen.addView(makeLabel(act, "Interval Cek Server Latar Belakang (3–60 detik):"));
        cardGen.addView(etInterval);
        root.addView(cardGen);

        // ---- KARTU 6: SERVER, STORAGE OFFLINE & AUTO-SYNC ----
        LinearLayout cardCache = makeCard(act, "6. Server, Data Offline & Storage pengawas.html");
        EditText etServer = new EditText(act);
        etServer.setText(prefs.getServerUrl());
        etServer.setTextSize(12.5f);
        etServer.setSingleLine(true);
        etServer.setTextColor(Color.parseColor("#0F172A"));
        etServer.setBackground(roundedCard(Color.parseColor("#F8FAFC"), Color.parseColor("#CBD5E1"), dp(act, 8)));
        etServer.setPadding(dp(act, 10), dp(act, 7), dp(act, 10), dp(act, 7));

        CheckBox cbAutoUpd = makeCheck(act, "Otomatis update pengawas.html saat terkoneksi", prefs.isAutoUpdateHtml());
        CheckBox cbOfflineCache = makeCheck(act, "Simpan semua data di storage saat offline (auto-sync saat online)", prefs.isOfflineCacheEnabled());

        TextView tvCacheInfo = new TextView(act);
        tvCacheInfo.setText(WebCacheManager.formatSummary(act) + "\n\n" + OfflineDataStore.formatOfflineSummary(act));
        tvCacheInfo.setTextSize(11.5f);
        tvCacheInfo.setTextColor(Color.parseColor("#334155"));
        tvCacheInfo.setBackground(roundedCard(Color.parseColor("#F1F5F9"), Color.TRANSPARENT, dp(act, 8)));
        tvCacheInfo.setPadding(dp(act, 10), dp(act, 8), dp(act, 10), dp(act, 8));

        cardCache.addView(makeLabel(act, "Alamat Server Pengawas:"));
        cardCache.addView(etServer);
        cardCache.addView(cbAutoUpd);
        cardCache.addView(cbOfflineCache);
        cardCache.addView(tvCacheInfo);

        AlertDialog dialog = new AlertDialog.Builder(act, android.R.style.Theme_DeviceDefault_Light_Dialog_Alert)
                .setTitle("Pengaturan " + AppConfig.APP_NAME)
                .setView(scroll)
                .setNegativeButton("Tutup", null)
                .setPositiveButton("Simpan Pengaturan", (d, w) -> {
                    prefs.setNotifViolationEnabled(cbViolNotif.isChecked());
                    prefs.setVibrateViolationEnabled(cbViolVib.isChecked());
                    prefs.setSoundViolationEnabled(cbViolSound.isChecked());
                    prefs.setViolationSoundType(spViolSound.getSelectedItemPosition());
                    prefs.setRepeatOnViolationIncrease(cbViolRepeat.isChecked());
                    prefs.setNotifSuspendedEnabled(cbSusp.isChecked());
                    prefs.setAlertExistingOnLogin(cbExisting.isChecked());
                    prefs.setViolationThreshold(parseIntSafe(etViolThreshold.getText().toString(), 1, 1, 10));
                    prefs.setViolationVibratePattern(spViolPat.getSelectedItemPosition());

                    prefs.setNotifTokenEnabled(cbTokNotif.isChecked());
                    prefs.setVibrateTokenEnabled(cbTokVib.isChecked());
                    prefs.setSoundTokenEnabled(cbTokSound.isChecked());
                    prefs.setTokenSoundType(spTokSound.getSelectedItemPosition());
                    prefs.setTokenVibratePattern(spTokPat.getSelectedItemPosition());

                    prefs.setNotifExamStartEnabled(cbStartNotif.isChecked());
                    prefs.setVibrateExamStartEnabled(cbStartVib.isChecked());
                    prefs.setSoundExamStartEnabled(cbStartSound.isChecked());
                    prefs.setExamStartSoundType(spStartSound.getSelectedItemPosition());
                    prefs.setNotifExamNowEnabled(cbStartNow.isChecked());
                    prefs.setExamStartLeadMinutes(parseIntSafe(etLeadMin.getText().toString(), 10, 1, 120));
                    prefs.setExamStartVibratePattern(spStartPat.getSelectedItemPosition());

                    prefs.setNotifExamEndEnabled(cbEndNotif.isChecked());
                    prefs.setVibrateExamEndEnabled(cbEndVib.isChecked());
                    prefs.setSoundExamEndEnabled(cbEndSound.isChecked());
                    prefs.setExamEndSoundType(spEndSound.getSelectedItemPosition());
                    prefs.setNotifAllStudentsDoneEnabled(cbAllDone.isChecked());
                    prefs.setExamEndVibratePattern(spEndPat.getSelectedItemPosition());

                    prefs.setBgServiceEnabled(cbBg.isChecked());
                    prefs.setNotifSoundEnabled(cbSound.isChecked());
                    prefs.setAlarmUseAlarmStream(cbAlarmStream.isChecked());
                    prefs.setAlarmDurationSec(parseIntSafe(etAlarmDur.getText().toString(), 5, 2, 30));
                    prefs.setNotifSwapEnabled(cbSwap.isChecked());
                    prefs.setShowFloatingSettingsBtn(cbFloat.isChecked());
                    prefs.setPollIntervalSec(parseIntSafe(etInterval.getText().toString(), 5, 3, 60));

                    String newUrl = etServer.getText().toString().trim();
                    if (!newUrl.isEmpty() && (newUrl.startsWith("http://") || newUrl.startsWith("https://"))) {
                        prefs.setServerUrl(newUrl);
                    }
                    prefs.setAutoUpdateHtml(cbAutoUpd.isChecked());
                    prefs.setOfflineCacheEnabled(cbOfflineCache.isChecked());

                    if (cb != null) cb.onSettingsSaved();
                    Toast.makeText(act, "Pengaturan disimpan & diterapkan!", Toast.LENGTH_SHORT).show();
                })
                .create();

        btnPickViolSound.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestPickCustomSound(AppConfig.EVENT_VIOLATION, "Pelanggaran");
        });
        btnPickTokSound.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestPickCustomSound(AppConfig.EVENT_TOKEN, "Token Baru");
        });
        btnPickStartSound.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestPickCustomSound(AppConfig.EVENT_EXAM_START, "Ujian Akan Mulai");
        });
        btnPickEndSound.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestPickCustomSound(AppConfig.EVENT_EXAM_END, "Ujian Selesai");
        });

        Button btnSyncOffline = makeSmallButton(act, "Sinkronkan Data Offline & Muat Data Live Sekarang",
                Color.parseColor("#059669"), Color.WHITE);
        btnSyncOffline.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestSyncOfflineNow();
        });

        Button btnCheckUpd = makeSmallButton(act, "Cek & Update pengawas.html Sekarang",
                Color.parseColor("#EA580C"), Color.WHITE);
        btnCheckUpd.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestCheckUpdate();
        });

        Button btnTestConn = makeSmallButton(act, "Tes Koneksi ke Server Sekarang",
                Color.parseColor("#E0F2FE"), Color.parseColor("#0369A1"));
        btnTestConn.setOnClickListener(v -> {
            if (cb != null) cb.onRequestTestConnection();
        });

        Button btnUploadHtml = makeSmallButton(act, "Upload pengawas.html Manual dari Ponsel",
                Color.parseColor("#DBEAFE"), Color.parseColor("#1D4ED8"));
        btnUploadHtml.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestManualUploadHtml();
        });

        Button btnReloadWeb = makeSmallButton(act, "Muat Ulang Halaman Dashboard",
                Color.parseColor("#DCFCE7"), Color.parseColor("#166534"));
        btnReloadWeb.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestReloadWebView();
        });

        Button btnResetAsset = makeSmallButton(act, "Reset ke pengawas.html Bawaan APK",
                Color.parseColor("#F1F5F9"), Color.parseColor("#334155"));
        btnResetAsset.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestResetAssetHtml();
        });

        Button btnClearOffline = makeSmallButton(act, "Hapus Cache Data Offline (Storage)",
                Color.parseColor("#FEE2E2"), Color.parseColor("#991B1B"));
        btnClearOffline.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestClearOfflineData();
        });

        cardCache.addView(btnSyncOffline);
        cardCache.addView(btnTestConn);
        cardCache.addView(btnCheckUpd);
        cardCache.addView(btnUploadHtml);
        cardCache.addView(btnReloadWeb);
        cardCache.addView(btnResetAsset);
        cardCache.addView(btnClearOffline);
        root.addView(cardCache);

        dialog.show();
    }
}
)CBTGEN";

std::string getSettingsDialogJava() {
    return std::string(TPL_SETTINGS_DIALOG_JAVA_P1)
         + TPL_SETTINGS_DIALOG_JAVA_P2
         + TPL_SETTINGS_DIALOG_JAVA_P3;
}

const char* TPL_MAIN_ACTIVITY_JAVA_P1 = R"CBTGEN(package {{PACKAGE_NAME}};

import android.annotation.SuppressLint;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.BroadcastReceiver;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.media.Ringtone;
import android.media.RingtoneManager;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.print.PrintAttributes;
import android.print.PrintDocumentAdapter;
import android.print.PrintManager;
import android.provider.OpenableColumns;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.webkit.CookieManager;
import android.webkit.JavascriptInterface;
import android.webkit.JsResult;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;
import org.json.JSONObject;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * Activity utama CBT-Pengawas.
 */
public class MainActivity extends Activity {

    private static final int REQ_WEB_FILE = 2001;
    private static final int REQ_MANUAL_HTML = 2002;
    private static final int REQ_NOTIF_PERM = 2003;
    private static final int REQ_PICK_CUSTOM_AUDIO = 2004;
    private static final int REQ_PICK_SYSTEM_RINGTONE = 2005;

    private PrefsManager prefs;
    private WebView webView;
    private FrameLayout splashOverlay;
    private ProgressBar splashProgress;
    private TextView splashStatus;
    private LinearLayout updateBanner;
    private TextView updateBannerText;
    private LinearLayout offlineBanner;
    private TextView offlineBannerText;
    private ImageView floatingSettingsBtn;

    private final Handler mainHandler = new Handler(Looper.getMainLooper());
    private final ExecutorService bgExecutor = Executors.newSingleThreadExecutor();
    private ConnectivityManager connectivityManager;
    private ConnectivityManager.NetworkCallback networkCallback;
    private BroadcastReceiver expiredReceiver;

    private ValueCallback<Uri[]> webFileCallback;
    private String pendingCustomSoundKey = "";
    private boolean splashDismissed = false;
    private long launchTimeMs = 0L;
    private boolean backPressedOnce = false;
    private boolean isUpdatingNow = false;
    private volatile boolean isCurrentlyOfflineUi = false;

    @SuppressLint({"SetJavaScriptEnabled", "ClickableViewAccessibility"})
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        launchTimeMs = System.currentTimeMillis();
        prefs = new PrefsManager(this);
        NotificationHelper.ensureChannels(this);

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            getWindow().setStatusBarColor(Color.parseColor("#E04A00"));
        }

        FrameLayout root = new FrameLayout(this);
        root.setLayoutParams(new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        webView = new WebView(this);
        webView.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        configureWebView();
        root.addView(webView);

        offlineBanner = buildOfflineBanner();
        root.addView(offlineBanner);

        updateBanner = buildUpdateBanner();
        root.addView(updateBanner);

        floatingSettingsBtn = buildFloatingSettingsButton();
        root.addView(floatingSettingsBtn);

        splashOverlay = buildSplashOverlay();
        root.addView(splashOverlay);

        setContentView(root);

        expiredReceiver = new BroadcastReceiver() {
            @Override
            public void onReceive(Context context, Intent intent) {
                runOnUiThread(() -> {
                    Toast.makeText(MainActivity.this,
                            "Sesi pengawas berakhir, silakan login kembali.", Toast.LENGTH_LONG).show();
                    if (webView != null) webView.loadUrl(prefs.getServerUrl());
                });
            }
        };
        if (Build.VERSION.SDK_INT >= 33) {
            registerReceiver(expiredReceiver, new IntentFilter(AppConfig.ACTION_SESSION_EXPIRED),
                    Context.RECEIVER_NOT_EXPORTED);
        } else {
            registerReceiver(expiredReceiver, new IntentFilter(AppConfig.ACTION_SESSION_EXPIRED));
        }

        registerNetworkWatcher();
        runStartupSequence();

        if (getIntent() != null && getIntent().getBooleanExtra(AppConfig.EXTRA_STOP_ALARM, false)) {
            AlarmSoundHelper.stopCurrentAlarm();
        }
        if (getIntent() != null && getIntent().getBooleanExtra(AppConfig.EXTRA_OPEN_SETTINGS, false)) {
            mainHandler.postDelayed(this::openSettingsDialog, 500);
        }
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        if (intent != null && intent.getBooleanExtra(AppConfig.EXTRA_STOP_ALARM, false)) {
            AlarmSoundHelper.stopCurrentAlarm();
        }
        if (intent != null && intent.getBooleanExtra(AppConfig.EXTRA_OPEN_SETTINGS, false)) {
            openSettingsDialog();
        }
    }

    private int dp(int val) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, val, getResources().getDisplayMetrics()));
    }

    private LinearLayout buildOfflineBanner() {
        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setVisibility(View.GONE);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.parseColor("#1E293B"));
        bg.setCornerRadius(dp(12));
        bg.setStroke(dp(1), Color.parseColor("#F59E0B"));
        bar.setBackground(bg);
        bar.setElevation(dp(7));
        bar.setPadding(dp(12), dp(8), dp(10), dp(8));
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP);
        lp.setMargins(dp(12), dp(8), dp(12), 0);
        bar.setLayoutParams(lp);

        offlineBannerText = new TextView(this);
        offlineBannerText.setText("Mode Offline • Menampilkan data tersimpan di storage");
        offlineBannerText.setTextColor(Color.parseColor("#FEF3C7"));
        offlineBannerText.setTextSize(11.8f);
        offlineBannerText.setTypeface(null, Typeface.BOLD);
        offlineBannerText.setLayoutParams(new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        bar.addView(offlineBannerText);

        Button btnRetry = new Button(this);
        btnRetry.setText("Sinkron");
        btnRetry.setAllCaps(false);
        btnRetry.setTextSize(11f);
        btnRetry.setTypeface(null, Typeface.BOLD);
        btnRetry.setTextColor(Color.parseColor("#0F172A"));
        GradientDrawable btnBg = new GradientDrawable();
        btnBg.setColor(Color.parseColor("#FACC15"));
        btnBg.setCornerRadius(dp(8));
        btnRetry.setBackground(btnBg);
        btnRetry.setMinimumHeight(dp(28));
        btnRetry.setPadding(dp(10), dp(3), dp(10), dp(3));
        btnRetry.setOnClickListener(v -> handleOnlineReconnect(true));
        bar.addView(btnRetry);
        return bar;
    }

    private LinearLayout buildUpdateBanner() {
        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setVisibility(View.GONE);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.parseColor("#EA580C"));
        bg.setCornerRadius(dp(14));
        bar.setBackground(bg);
        bar.setElevation(dp(8));
        int p = dp(10);
        bar.setPadding(dp(14), p, dp(10), p);
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP);
        lp.setMargins(dp(12), dp(10), dp(12), 0);
        bar.setLayoutParams(lp);

        updateBannerText = new TextView(this);
        updateBannerText.setText("Pembaruan pengawas.html tersedia!");
        updateBannerText.setTextColor(Color.WHITE);
        updateBannerText.setTextSize(12.5f);
        updateBannerText.setTypeface(null, Typeface.BOLD);
        LinearLayout.LayoutParams txtLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        updateBannerText.setLayoutParams(txtLp);
        bar.addView(updateBannerText);

        Button btnReload = new Button(this);
        btnReload.setText("Muat Ulang");
        btnReload.setAllCaps(false);
        btnReload.setTextSize(11.5f);
        btnReload.setTypeface(null, Typeface.BOLD);
        btnReload.setTextColor(Color.parseColor("#EA580C"));
        GradientDrawable btnBg = new GradientDrawable();
        btnBg.setColor(Color.WHITE);
        btnBg.setCornerRadius(dp(8));
        btnReload.setBackground(btnBg);
        btnReload.setMinimumHeight(dp(30));
        btnReload.setPadding(dp(10), dp(4), dp(10), dp(4));
        btnReload.setOnClickListener(v -> {
            bar.setVisibility(View.GONE);
            webView.loadUrl(prefs.getServerUrl());
        });
        bar.addView(btnReload);

        TextView btnClose = new TextView(this);
        btnClose.setText("  ✕ ");
        btnClose.setTextColor(Color.WHITE);
        btnClose.setTextSize(15f);
        btnClose.setOnClickListener(v -> bar.setVisibility(View.GONE));
        bar.addView(btnClose);
        return bar;
    }

    @SuppressLint("ClickableViewAccessibility")
    private ImageView buildFloatingSettingsButton() {
        ImageView btn = new ImageView(this);
        btn.setImageResource(R.drawable.ic_gear);
        int sz = dp(48);
        int pad = dp(12);
        btn.setPadding(pad, pad, pad, pad);
        GradientDrawable bg = new GradientDrawable();
        bg.setShape(GradientDrawable.OVAL);
        bg.setColor(Color.parseColor("#EA580C"));
        bg.setStroke(dp(2), Color.WHITE);
        btn.setBackground(bg);
        btn.setElevation(dp(8));
        btn.setAlpha(0.88f);
        btn.setContentDescription("Pengaturan");

        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(sz, sz, Gravity.BOTTOM | Gravity.END);
        lp.setMargins(0, 0, dp(16), dp(22));
        btn.setLayoutParams(lp);
        btn.setVisibility(prefs.isShowFloatingSettingsBtn() ? View.VISIBLE : View.GONE);

        float savedX = prefs.getFloatingBtnX();
        float savedY = prefs.getFloatingBtnY();
        if (savedX >= 0 && savedY >= 0) {
            btn.post(() -> {
                btn.setX(savedX);
                btn.setY(savedY);
            });
        }

        final float[] dragState = new float[4];
        btn.setOnTouchListener((v, ev) -> {
            switch (ev.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    v.setAlpha(1f);
                    dragState[0] = v.getX() - ev.getRawX();
                    dragState[1] = v.getY() - ev.getRawY();
                    dragState[2] = ev.getRawX();
                    dragState[3] = ev.getRawY();
                    return true;
                case MotionEvent.ACTION_MOVE:
                    View parent = (View) v.getParent();
                    float nx = Math.max(0, Math.min(parent.getWidth() - v.getWidth(), ev.getRawX() + dragState[0]));
                    float ny = Math.max(0, Math.min(parent.getHeight() - v.getHeight(), ev.getRawY() + dragState[1]));
                    v.setX(nx);
                    v.setY(ny);
                    return true;
                case MotionEvent.ACTION_UP:
                    v.setAlpha(0.88f);
                    float dist = Math.abs(ev.getRawX() - dragState[2]) + Math.abs(ev.getRawY() - dragState[3]);
                    if (dist < dp(12)) {
                        openSettingsDialog();
                    } else {
                        prefs.setFloatingBtnPos(v.getX(), v.getY());
                    }
                    return true;
            }
            return false;
        });
        return btn;
    }
)CBTGEN";

const char* TPL_MAIN_ACTIVITY_JAVA_P2 = R"CBTGEN(
    private FrameLayout buildSplashOverlay() {
        FrameLayout overlay = new FrameLayout(this);
        overlay.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        overlay.setBackgroundResource(R.drawable.bg_orange_gradient);
        overlay.setClickable(true);

        ImageView img = new ImageView(this);
        img.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        img.setImageResource(R.drawable.splash_bg);
        img.setScaleType(ImageView.ScaleType.CENTER_CROP);
        overlay.addView(img);

        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setGravity(Gravity.CENTER_HORIZONTAL);
        GradientDrawable panelBg = new GradientDrawable();
        panelBg.setColor(Color.parseColor("#38000000"));
        panelBg.setCornerRadius(dp(16));
        panel.setBackground(panelBg);
        panel.setPadding(dp(18), dp(12), dp(18), dp(14));

        FrameLayout.LayoutParams panelLp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM);
        panelLp.setMargins(dp(34), 0, dp(34), dp(68));
        panel.setLayoutParams(panelLp);

        splashStatus = new TextView(this);
        splashStatus.setText("Menyiapkan penyimpanan lokal...");
        splashStatus.setTextColor(Color.WHITE);
        splashStatus.setTextSize(12.5f);
        splashStatus.setTypeface(null, Typeface.BOLD);
        splashStatus.setGravity(Gravity.CENTER);
        splashStatus.setPadding(0, 0, 0, dp(8));
        panel.addView(splashStatus);

        splashProgress = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        splashProgress.setMax(100);
        splashProgress.setProgress(12);
        splashProgress.setProgressDrawable(getResources().getDrawable(R.drawable.progress_splash, getTheme()));
        LinearLayout.LayoutParams pbLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(8));
        splashProgress.setLayoutParams(pbLp);
        panel.addView(splashProgress);

        overlay.addView(panel);
        return overlay;
    }

    @SuppressLint("SetJavaScriptEnabled")
    private void configureWebView() {
        WebSettings ws = webView.getSettings();
        ws.setJavaScriptEnabled(true);
        ws.setDomStorageEnabled(true);
        ws.setDatabaseEnabled(true);
        ws.setAllowFileAccess(true);
        ws.setLoadWithOverviewMode(true);
        ws.setUseWideViewPort(true);
        ws.setBuiltInZoomControls(true);
        ws.setDisplayZoomControls(false);
        ws.setCacheMode(WebSettings.LOAD_DEFAULT);
        ws.setMixedContentMode(WebSettings.MIXED_CONTENT_COMPATIBILITY_MODE);
        ws.setUserAgentString(ws.getUserAgentString() + " CBT-Pengawas-APK/" + AppConfig.VERSION_NAME);

        try {
            CookieManager cm = CookieManager.getInstance();
            cm.setAcceptCookie(true);
            cm.setAcceptThirdPartyCookies(webView, true);
        } catch (Exception ignored) {}

        webView.addJavascriptInterface(new AndroidBridge(), "AndroidBridge");

        webView.setWebViewClient(new WebViewClient() {
            @Override
            public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
                try {
                    if (request != null && request.isForMainFrame()
                            && "GET".equalsIgnoreCase(request.getMethod())) {
                        String reqUrl = request.getUrl() != null ? request.getUrl().toString() : "";
                        if (AppConfig.isTargetPageRequest(reqUrl, prefs.getServerUrl())) {
                            byte[] htmlBytes = WebCacheManager.buildInjectedHtml(MainActivity.this);
                            Map<String, String> headers = new HashMap<>();
                            headers.put("Cache-Control", "no-store, no-cache, must-revalidate");
                            headers.put("Pragma", "no-cache");
                            return new WebResourceResponse(
                                    "text/html", "UTF-8", 200, "OK", headers,
                                    new ByteArrayInputStream(htmlBytes));
                        }
                    }
                } catch (Exception ignored) {}
                return super.shouldInterceptRequest(view, request);
            }

            @Override
            public void onPageFinished(WebView view, String url) {
                super.onPageFinished(view, url);
                setSplashUi(100, "Siap digunakan!");
                dismissSplashWithMinDelay();
            }
        });

        webView.setWebChromeClient(new WebChromeClient() {
            @Override
            public boolean onJsAlert(WebView view, String url, String message, JsResult result) {
                new AlertDialog.Builder(MainActivity.this, android.R.style.Theme_DeviceDefault_Light_Dialog_Alert)
                        .setTitle(AppConfig.APP_NAME)
                        .setMessage(message)
                        .setPositiveButton("OK", (d, w) -> result.confirm())
                        .setOnCancelListener(d -> result.cancel())
                        .show();
                return true;
            }

            @Override
            public boolean onJsConfirm(WebView view, String url, String message, JsResult result) {
                new AlertDialog.Builder(MainActivity.this, android.R.style.Theme_DeviceDefault_Light_Dialog_Alert)
                        .setTitle("Konfirmasi")
                        .setMessage(message)
                        .setPositiveButton("Ya", (d, w) -> result.confirm())
                        .setNegativeButton("Batal", (d, w) -> result.cancel())
                        .setOnCancelListener(d -> result.cancel())
                        .show();
                return true;
            }

            @Override
            public boolean onShowFileChooser(WebView webView, ValueCallback<Uri[]> filePathCallback,
                                             FileChooserParams fileChooserParams) {
                if (webFileCallback != null) {
                    webFileCallback.onReceiveValue(null);
                }
                webFileCallback = filePathCallback;
                try {
                    Intent chooser = fileChooserParams.createIntent();
                    startActivityForResult(chooser, REQ_WEB_FILE);
                    return true;
                } catch (Exception e) {
                    webFileCallback = null;
                    return false;
                }
            }
        });
    }

    private void runStartupSequence() {
        mainHandler.postDelayed(this::dismissSplashWithMinDelay, 8000);

        bgExecutor.execute(() -> {
            setSplashUi(20, "Menyiapkan penyimpanan lokal pengawas.html...");
            WebCacheManager.ensureSeeded(MainActivity.this);

            setSplashUi(45, "Menghubungkan ke server ExamBrow...");
            boolean online = WebCacheManager.pingServer(MainActivity.this);

            if (online) {
                isCurrentlyOfflineUi = false;
                if (OfflineDataStore.getPendingCount(MainActivity.this) > 0) {
                    setSplashUi(60, "Menyinkronkan data offline ke server...");
                    OfflineDataStore.flushPendingQueue(MainActivity.this);
                }
                if (prefs.isAutoUpdateHtml()) {
                    setSplashUi(76, "Memeriksa pembaruan pengawas.html...");
                    WebCacheManager.UpdateResult res = WebCacheManager.checkAndUpdateFromServer(MainActivity.this, false);
                    if (res.status == WebCacheManager.UpdateStatus.UPDATED) {
                        setSplashUi(90, "Pembaruan pengawas.html terpasang!");
                    } else {
                        setSplashUi(90, "Terhubung! Membuka versi terbaru...");
                    }
                } else {
                    setSplashUi(90, "Terhubung ke server! Membuka dashboard...");
                }
            } else {
                isCurrentlyOfflineUi = true;
                setSplashUi(90, "Mode Offline — memuat data tersimpan di storage...");
            }

            runOnUiThread(() -> {
                updateOfflineBannerUi(isCurrentlyOfflineUi, null);
                webView.loadUrl(prefs.getServerUrl());
                if (!prefs.getSessionToken().isEmpty() && prefs.isBgServiceEnabled()) {
                    ProctorMonitorService.startOrReload(MainActivity.this);
                }
            });
        });
    }

    private void setSplashUi(int progress, String msg) {
        runOnUiThread(() -> {
            if (splashProgress != null) splashProgress.setProgress(progress);
            if (splashStatus != null) splashStatus.setText(msg);
        });
    }

    private void dismissSplashWithMinDelay() {
        if (splashDismissed) return;
        long elapsed = System.currentTimeMillis() - launchTimeMs;
        long waitMs = Math.max(0, 1700L - elapsed);
        mainHandler.postDelayed(() -> {
            if (splashDismissed || splashOverlay == null) return;
            splashDismissed = true;
            splashOverlay.animate().alpha(0f).setDuration(380)
                    .withEndAction(() -> {
                        splashOverlay.setVisibility(View.GONE);
                        requestNotificationPermissionIfNeeded();
                    }).start();
        }, waitMs);
    }

    private void requestNotificationPermissionIfNeeded() {
        if (Build.VERSION.SDK_INT >= 33) {
            if (checkSelfPermission("android.permission.POST_NOTIFICATIONS") != PackageManager.PERMISSION_GRANTED) {
                requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, REQ_NOTIF_PERM);
            }
        }
    }
)CBTGEN";

const char* TPL_MAIN_ACTIVITY_JAVA_P3 = R"CBTGEN(
    private void registerNetworkWatcher() {
        try {
            connectivityManager = (ConnectivityManager) getSystemService(Context.CONNECTIVITY_SERVICE);
            if (connectivityManager == null) return;
            networkCallback = new ConnectivityManager.NetworkCallback() {
                @Override
                public void onAvailable(Network network) {
                    handleOnlineReconnect(false);
                }

                @Override
                public void onLost(Network network) {
                    if (!hasActiveInternet()) {
                        isCurrentlyOfflineUi = true;
                        updateOfflineBannerUi(true, null);
                    }
                }
            };
            connectivityManager.registerDefaultNetworkCallback(networkCallback);
        } catch (Exception ignored) {}
    }

    private boolean hasActiveInternet() {
        try {
            if (connectivityManager == null) return false;
            Network net = connectivityManager.getActiveNetwork();
            if (net == null) return false;
            NetworkCapabilities nc = connectivityManager.getNetworkCapabilities(net);
            return nc != null && nc.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET);
        } catch (Exception e) {
            return false;
        }
    }

    private void updateOfflineBannerUi(boolean offline, String customMsg) {
        runOnUiThread(() -> {
            if (offlineBanner == null || offlineBannerText == null) return;
            if (offline) {
                int pending = OfflineDataStore.getPendingCount(MainActivity.this);
                String txt = customMsg != null ? customMsg
                        : (pending > 0
                        ? "Mode Offline • Data dari storage (" + pending + " antrean siap sinkron)"
                        : "Mode Offline • Data dari storage lokal (otomatis update saat online)");
                offlineBannerText.setText(txt);
                offlineBanner.setVisibility(View.VISIBLE);
            } else if (customMsg != null && !customMsg.isEmpty()) {
                offlineBannerText.setText(customMsg);
                offlineBanner.setVisibility(View.VISIBLE);
            } else {
                offlineBanner.setVisibility(View.GONE);
            }
        });
    }

    /** Dipanggil otomatis begitu koneksi kembali online atau tombol Sinkron ditekan. */
    private void handleOnlineReconnect(boolean manualTrigger) {
        if (isUpdatingNow) return;
        isUpdatingNow = true;
        if (manualTrigger || isCurrentlyOfflineUi) {
            updateOfflineBannerUi(false, "Kembali Online • Menyinkronkan data terbaru...");
        }
        bgExecutor.execute(() -> {
            try {
                boolean serverReachable = WebCacheManager.pingServer(MainActivity.this);
                if (!serverReachable) {
                    isCurrentlyOfflineUi = true;
                    updateOfflineBannerUi(true, null);
                    if (manualTrigger) {
                        runOnUiThread(() -> Toast.makeText(MainActivity.this,
                                "Server belum dapat dijangkau — tetap di Mode Offline.", Toast.LENGTH_SHORT).show());
                    }
                    return;
                }

                // 1. Kirim semua antrean perubahan offline (Berita Acara / aksi pengawas)
                OfflineDataStore.SyncResult syncRes = OfflineDataStore.flushPendingQueue(MainActivity.this);

                // 2. Cek update otomatis pengawas.html
                boolean htmlUpdated = false;
                if (prefs.isAutoUpdateHtml()) {
                    WebCacheManager.UpdateResult htmlRes =
                            WebCacheManager.checkAndUpdateFromServer(MainActivity.this, false);
                    htmlUpdated = (htmlRes.status == WebCacheManager.UpdateStatus.UPDATED);
                }

                boolean wasOffline = isCurrentlyOfflineUi;
                isCurrentlyOfflineUi = false;
                final boolean finalHtmlUpdated = htmlUpdated;

                runOnUiThread(() -> {
                    updateOfflineBannerUi(false, null);
                    if (finalHtmlUpdated) {
                        Toast.makeText(MainActivity.this,
                                "Kembali Online! pengawas.html & data terbaru langsung diterapkan.",
                                Toast.LENGTH_LONG).show();
                        if (webView != null) webView.loadUrl(prefs.getServerUrl());
                    } else if (wasOffline || manualTrigger || syncRes.syncedCount > 0) {
                        triggerWebViewLiveRefresh();
                        String msg = syncRes.syncedCount > 0
                                ? "Online! " + syncRes.syncedCount + " data offline tersinkron & tampilan diperbarui."
                                : "Kembali Online! Data langsung diperbarui dari server.";
                        Toast.makeText(MainActivity.this, msg, Toast.LENGTH_SHORT).show();
                    }
                });
            } finally {
                isUpdatingNow = false;
            }
        });
    }

    private void triggerWebViewLiveRefresh() {
        if (webView == null) return;
        webView.evaluateJavascript(
                "try{"
                        + "if(typeof lastEventSeq!=='undefined')lastEventSeq=0;"
                        + "if(typeof lastScopeSig!=='undefined')lastScopeSig='';"
                        + "if(typeof muatDataBeritaAcaraStore==='function')muatDataBeritaAcaraStore();"
                        + "if(typeof pollProctorLive==='function')pollProctorLive(true);"
                        + "if(typeof muatDataTukarJadwal==='function'&&typeof activeProctorTab!=='undefined'&&activeProctorTab==='tukar-jadwal')muatDataTukarJadwal(false);"
                        + "}catch(e){}", null);
    }

    private void triggerBackgroundHtmlUpdate(boolean force, boolean showFeedbackWhenLatest) {
        if (isUpdatingNow) return;
        isUpdatingNow = true;
        bgExecutor.execute(() -> {
            try {
                WebCacheManager.UpdateResult res = WebCacheManager.checkAndUpdateFromServer(MainActivity.this, force);
                runOnUiThread(() -> {
                    if (res.status == WebCacheManager.UpdateStatus.UPDATED) {
                        updateBannerText.setText("Update pengawas.html tersimpan (" + res.shaShort + ")!");
                        updateBanner.setVisibility(View.VISIBLE);
                        Toast.makeText(MainActivity.this, res.message, Toast.LENGTH_LONG).show();
                    } else if (showFeedbackWhenLatest) {
                        Toast.makeText(MainActivity.this, res.message, Toast.LENGTH_SHORT).show();
                    }
                });
            } finally {
                isUpdatingNow = false;
            }
        });
    }

    private void showCustomSoundPickerChooser(String eventKey, String eventLabel) {
        pendingCustomSoundKey = eventKey;
        boolean hasExisting = AlarmSoundHelper.hasCustomSound(this, eventKey);
        String[] options = hasExisting
                ? new String[] {
                        "Pilih Nada Bawaan Android (Ringtone / Alarm / Notif)",
                        "Pilih File Audio dari Ponsel (MP3 / WAV / OGG / M4A)",
                        "Hapus Audio Custom (" + AlarmSoundHelper.getCustomSoundLabel(this, eventKey) + ")"
                }
                : new String[] {
                        "Pilih Nada Bawaan Android (Ringtone / Alarm / Notif)",
                        "Pilih File Audio dari Ponsel (MP3 / WAV / OGG / M4A)"
                };

        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Light_Dialog_Alert)
                .setTitle("Audio Custom: " + eventLabel)
                .setItems(options, (d, which) -> {
                    if (which == 0) {
                        try {
                            Intent intent = new Intent(RingtoneManager.ACTION_RINGTONE_PICKER);
                            intent.putExtra(RingtoneManager.EXTRA_RINGTONE_TYPE, RingtoneManager.TYPE_ALL);
                            intent.putExtra(RingtoneManager.EXTRA_RINGTONE_TITLE, "Pilih Nada Android — " + eventLabel);
                            intent.putExtra(RingtoneManager.EXTRA_RINGTONE_SHOW_SILENT, false);
                            intent.putExtra(RingtoneManager.EXTRA_RINGTONE_SHOW_DEFAULT, true);
                            String curUri = prefs.getCustomSoundUri(eventKey);
                            if (curUri != null && !curUri.isEmpty()) {
                                intent.putExtra(RingtoneManager.EXTRA_RINGTONE_EXISTING_URI, Uri.parse(curUri));
                            }
                            startActivityForResult(intent, REQ_PICK_SYSTEM_RINGTONE);
                        } catch (Exception e) {
                            Toast.makeText(MainActivity.this, "Pemilih nada Android tidak tersedia.", Toast.LENGTH_SHORT).show();
                        }
                    } else if (which == 1) {
                        try {
                            Intent i = new Intent(Intent.ACTION_GET_CONTENT);
                            i.setType("audio/*");
                            i.addCategory(Intent.CATEGORY_OPENABLE);
                            startActivityForResult(Intent.createChooser(i, "Pilih File Audio (" + eventLabel + ")"),
                                    REQ_PICK_CUSTOM_AUDIO);
                        } catch (Exception e) {
                            Toast.makeText(MainActivity.this, "Pemilih file audio tidak tersedia.", Toast.LENGTH_SHORT).show();
                        }
                    } else if (which == 2) {
                        AlarmSoundHelper.clearCustomSound(MainActivity.this, eventKey);
                        Toast.makeText(MainActivity.this, "Audio custom dihapus.", Toast.LENGTH_SHORT).show();
                        openSettingsDialog();
                    }
                })
                .setNegativeButton("Batal", (d, w) -> openSettingsDialog())
                .show();
    }

    private void applyCustomSoundTypeForEvent(String eventKey) {
        if (AppConfig.EVENT_VIOLATION.equals(eventKey)) {
            prefs.setSoundViolationEnabled(true);
            prefs.setViolationSoundType(AlarmSoundHelper.SOUND_TYPE_CUSTOM);
        } else if (AppConfig.EVENT_TOKEN.equals(eventKey)) {
            prefs.setSoundTokenEnabled(true);
            prefs.setTokenSoundType(AlarmSoundHelper.SOUND_TYPE_CUSTOM);
        } else if (AppConfig.EVENT_EXAM_START.equals(eventKey)) {
            prefs.setSoundExamStartEnabled(true);
            prefs.setExamStartSoundType(AlarmSoundHelper.SOUND_TYPE_CUSTOM);
        } else if (AppConfig.EVENT_EXAM_END.equals(eventKey)) {
            prefs.setSoundExamEndEnabled(true);
            prefs.setExamEndSoundType(AlarmSoundHelper.SOUND_TYPE_CUSTOM);
        }
    }

    private String queryDisplayName(Uri uri) {
        if (uri == null) return "Audio Custom";
        try (Cursor c = getContentResolver().query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                int idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (idx >= 0) {
                    String n = c.getString(idx);
                    if (n != null && !n.trim().isEmpty()) return n.trim();
                }
            }
        } catch (Exception ignored) {}
        String seg = uri.getLastPathSegment();
        return (seg != null && !seg.isEmpty()) ? seg : "Audio Custom";
    }

    private void openSettingsDialog() {
        SettingsDialogHelper.show(this, new SettingsDialogHelper.Callbacks() {
            @Override
            public void onSettingsSaved() {
                floatingSettingsBtn.setVisibility(prefs.isShowFloatingSettingsBtn() ? View.VISIBLE : View.GONE);
                ProctorMonitorService.startOrReload(MainActivity.this);
            }

            @Override
            public void onRequestTestConnection() {
                Toast.makeText(MainActivity.this, "Menguji koneksi ke server...", Toast.LENGTH_SHORT).show();
                bgExecutor.execute(() -> {
                    String report = WebCacheManager.testServerConnection(MainActivity.this);
                    runOnUiThread(() -> new AlertDialog.Builder(MainActivity.this,
                            android.R.style.Theme_DeviceDefault_Light_Dialog_Alert)
                            .setTitle("Hasil Tes Koneksi Server")
                            .setMessage(report)
                            .setPositiveButton("Tutup", null)
                            .show());
                });
            }

            @Override
            public void onRequestCheckUpdate() {
                Toast.makeText(MainActivity.this, "Memeriksa pembaruan di server...", Toast.LENGTH_SHORT).show();
                triggerBackgroundHtmlUpdate(true, true);
            }

            @Override
            public void onRequestManualUploadHtml() {
                try {
                    Intent i = new Intent(Intent.ACTION_GET_CONTENT);
                    i.setType("text/html");
                    i.addCategory(Intent.CATEGORY_OPENABLE);
                    startActivityForResult(Intent.createChooser(i, "Pilih file pengawas.html"), REQ_MANUAL_HTML);
                } catch (Exception e) {
                    Toast.makeText(MainActivity.this, "Tidak ada pemilih file di perangkat.", Toast.LENGTH_SHORT).show();
                }
            }

            @Override
            public void onRequestResetAssetHtml() {
                boolean ok = WebCacheManager.resetToBundledAsset(MainActivity.this);
                Toast.makeText(MainActivity.this,
                        ok ? "Berhasil dikembalikan ke pengawas.html bawaan APK!" : "Gagal mereset file.",
                        Toast.LENGTH_SHORT).show();
                if (ok) webView.loadUrl(prefs.getServerUrl());
            }

            @Override
            public void onRequestReloadWebView() {
                webView.loadUrl(prefs.getServerUrl());
                Toast.makeText(MainActivity.this, "Memuat ulang dari storage...", Toast.LENGTH_SHORT).show();
            }

            @Override
            public void onRequestPickCustomSound(String eventKey, String eventLabel) {
                showCustomSoundPickerChooser(eventKey, eventLabel);
            }

            @Override
            public void onRequestSyncOfflineNow() {
                handleOnlineReconnect(true);
            }

            @Override
            public void onRequestClearOfflineData() {
                OfflineDataStore.clearAllOfflineData(MainActivity.this);
                Toast.makeText(MainActivity.this, "Cache data offline di storage telah dibersihkan.", Toast.LENGTH_SHORT).show();
            }
        });
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQ_WEB_FILE) {
            if (webFileCallback != null) {
                Uri[] res = WebChromeClient.FileChooserParams.parseResult(resultCode, data);
                webFileCallback.onReceiveValue(res);
                webFileCallback = null;
            }
        } else if (requestCode == REQ_MANUAL_HTML && resultCode == RESULT_OK && data != null && data.getData() != null) {
            Uri uri = data.getData();
            bgExecutor.execute(() -> {
                try (InputStream is = getContentResolver().openInputStream(uri)) {
                    if (is == null) throw new IllegalStateException("File kosong");
                    ByteArrayOutputStream bos = new ByteArrayOutputStream();
                    byte[] buf = new byte[8192];
                    int n;
                    while ((n = is.read(buf)) != -1) bos.write(buf, 0, n);
                    boolean saved = WebCacheManager.saveUploadedHtml(MainActivity.this, bos.toByteArray());
                    runOnUiThread(() -> {
                        if (saved) {
                            Toast.makeText(MainActivity.this,
                                    "pengawas.html berhasil disimpan ke storage! Memuat ulang...",
                                    Toast.LENGTH_LONG).show();
                            webView.loadUrl(prefs.getServerUrl());
                        } else {
                            Toast.makeText(MainActivity.this,
                                    "File bukan dokumen HTML yang valid.", Toast.LENGTH_LONG).show();
                        }
                    });
                } catch (Exception e) {
                    runOnUiThread(() -> Toast.makeText(MainActivity.this,
                            "Gagal membaca file: " + e.getMessage(), Toast.LENGTH_LONG).show());
                }
            });
        } else if (requestCode == REQ_PICK_CUSTOM_AUDIO && resultCode == RESULT_OK && data != null && data.getData() != null) {
            Uri uri = data.getData();
            String key = pendingCustomSoundKey;
            String displayName = queryDisplayName(uri);
            bgExecutor.execute(() -> {
                boolean ok = false;
                try (InputStream is = getContentResolver().openInputStream(uri)) {
                    ok = AlarmSoundHelper.saveCustomAudioFile(MainActivity.this, key, is, displayName);
                } catch (Exception ignored) {}
                final boolean saved = ok;
                runOnUiThread(() -> {
                    if (saved) {
                        applyCustomSoundTypeForEvent(key);
                        Toast.makeText(MainActivity.this,
                                "Audio custom tersimpan: " + displayName, Toast.LENGTH_LONG).show();
                    } else {
                        Toast.makeText(MainActivity.this,
                                "Gagal menyimpan file audio (pastikan ukuran <= 12 MB).", Toast.LENGTH_LONG).show();
                    }
                    openSettingsDialog();
                });
            });
        } else if (requestCode == REQ_PICK_SYSTEM_RINGTONE && resultCode == RESULT_OK && data != null) {
            Uri uri = data.getParcelableExtra(RingtoneManager.EXTRA_RINGTONE_PICKED_URI);
            String key = pendingCustomSoundKey;
            if (uri != null) {
                String title = "Nada Sistem Android";
                try {
                    Ringtone rt = RingtoneManager.getRingtone(this, uri);
                    if (rt != null) {
                        String t = rt.getTitle(this);
                        if (t != null && !t.trim().isEmpty()) title = t.trim();
                    }
                } catch (Exception ignored) {}
                AlarmSoundHelper.saveCustomRingtoneUri(this, key, uri.toString(), title);
                applyCustomSoundTypeForEvent(key);
                Toast.makeText(this, "Nada Android dipilih: " + title, Toast.LENGTH_LONG).show();
            }
            openSettingsDialog();
        }
    }

    @Override
    public void onBackPressed() {
        if (webView != null && webView.canGoBack()) {
            webView.goBack();
            return;
        }
        if (backPressedOnce) {
            moveTaskToBack(true);
            return;
        }
        backPressedOnce = true;
        Toast.makeText(this, "Tekan kembali sekali lagi untuk meminimalkan (pantau tetap aktif).",
                Toast.LENGTH_SHORT).show();
        mainHandler.postDelayed(() -> backPressedOnce = false, 2000);
    }

    @Override
    protected void onDestroy() {
        try {
            if (connectivityManager != null && networkCallback != null) {
                connectivityManager.unregisterNetworkCallback(networkCallback);
            }
        } catch (Exception ignored) {}
        try {
            if (expiredReceiver != null) unregisterReceiver(expiredReceiver);
        } catch (Exception ignored) {}
        bgExecutor.shutdownNow();
        if (webView != null) {
            webView.destroy();
        }
        super.onDestroy();
    }

    /** Bridge JavaScript <-> Android Native. */
    private class AndroidBridge {
        @JavascriptInterface
        public String getServerOrigin() {
            return AppConfig.extractOrigin(prefs.getServerUrl());
        }

        @JavascriptInterface
        public String getSavedSessionJson() {
            return prefs.getSessionJson();
        }

        @JavascriptInterface
        public void onSessionChanged(String sessionJson) {
            if (sessionJson == null || sessionJson.trim().isEmpty()) {
                prefs.clearSession();
                ProctorMonitorService.stop(MainActivity.this);
                return;
            }
            try {
                JSONObject o = new JSONObject(sessionJson);
                String tok = o.optString("token", "");
                String user = o.optString("username", "");
                String nama = o.optString("nama", "Pengawas");
                if (!tok.isEmpty()) {
                    prefs.saveSession(sessionJson, tok, user, nama);
                    ProctorMonitorService.startOrReload(MainActivity.this);
                }
            } catch (Exception ignored) {}
        }

        @JavascriptInterface
        public void onLivePayload(String jsonPayload) {
            bgExecutor.execute(() -> LiveEventAnalyzer.analyze(MainActivity.this, jsonPayload));
        }

        @JavascriptInterface
        public boolean isOfflineCacheEnabled() {
            return prefs.isOfflineCacheEnabled();
        }

        @JavascriptInterface
        public void saveOfflineApiData(String url, String jsonPayload) {
            bgExecutor.execute(() -> OfflineDataStore.saveApiSnapshot(MainActivity.this, url, jsonPayload));
        }

        @JavascriptInterface
        public String getOfflineApiData(String url) {
            return OfflineDataStore.readApiSnapshot(MainActivity.this, url);
        }

        @JavascriptInterface
        public boolean enqueueOfflinePost(String url, String bodyJson) {
            boolean ok = OfflineDataStore.enqueueOfflinePost(MainActivity.this, url, bodyJson);
            if (ok) {
                isCurrentlyOfflineUi = true;
                updateOfflineBannerUi(true, null);
                runOnUiThread(() -> Toast.makeText(MainActivity.this,
                        "Offline: Perubahan disimpan di storage & otomatis dikirim saat online.",
                        Toast.LENGTH_SHORT).show());
            }
            return ok;
        }

        @JavascriptInterface
        public void onNetworkStateHint(boolean online) {
            if (online) {
                if (isCurrentlyOfflineUi) {
                    handleOnlineReconnect(false);
                }
            } else if (!isCurrentlyOfflineUi) {
                isCurrentlyOfflineUi = true;
                updateOfflineBannerUi(true, null);
            }
        }

        @JavascriptInterface
        public void copyToClipboard(String text) {
            runOnUiThread(() -> {
                ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
                if (cm != null) {
                    cm.setPrimaryClip(ClipData.newPlainText("CBT-Pengawas", text));
                }
                Toast.makeText(MainActivity.this, "Disalin: " + text, Toast.LENGTH_SHORT).show();
            });
        }

        @JavascriptInterface
        public void printCurrentPage() {
            runOnUiThread(() -> {
                try {
                    PrintManager pm = (PrintManager) getSystemService(Context.PRINT_SERVICE);
                    if (pm != null && webView != null) {
                        PrintDocumentAdapter adapter = webView.createPrintDocumentAdapter("Berita_Acara_CBT");
                        pm.print("Berita Acara & Daftar Hadir", adapter,
                                new PrintAttributes.Builder().build());
                    }
                } catch (Exception e) {
                    Toast.makeText(MainActivity.this, "Gagal membuka cetak PDF: " + e.getMessage(),
                            Toast.LENGTH_SHORT).show();
                }
            });
        }

        @JavascriptInterface
        public void openNativeSettings() {
            runOnUiThread(MainActivity.this::openSettingsDialog);
        }
    }
}
)CBTGEN";

std::string getMainActivityJava() {
    return std::string(TPL_MAIN_ACTIVITY_JAVA_P1)
         + TPL_MAIN_ACTIVITY_JAVA_P2
         + TPL_MAIN_ACTIVITY_JAVA_P3;
}

// ============================================================================
// 5. FUNGSI PEMBANGUN SELURUH STRUKTUR PROYEK ANDROID + WORKFLOW
// ============================================================================
void generateProject(const GeneratorConfig& cfg) {
    fs::path outDir(cfg.outputDir);
    std::string pkgPath = packageToPath(cfg.packageName);
    fs::path appMain = outDir / "app" / "src" / "main";
    fs::path javaDir = appMain / "java" / pkgPath;
    fs::path resDir = appMain / "res";
    fs::path assetsDir = appMain / "assets";

    std::cout << "\n==========================================================\n";
    std::cout << "  CBT-PENGAWAS APK PROJECT GENERATOR (C++17)\n";
    std::cout << "==========================================================\n";
    std::cout << "  Nama Aplikasi : " << cfg.appName << "\n";
    std::cout << "  Package Name  : " << cfg.packageName << "\n";
    std::cout << "  Server Target : " << cfg.serverUrl << "\n";
    std::cout << "  Versi APK     : " << cfg.versionName << " (code " << cfg.versionCode << ")\n";
    std::cout << "  Output Proyek : " << fs::absolute(outDir).string() << "\n";
    std::cout << "----------------------------------------------------------\n";

    // 1. Konfigurasi Gradle & Asset Optimizer
    writeTextFile(outDir / "build.gradle", applyTokens(TPL_ROOT_BUILD_GRADLE, cfg));
    writeTextFile(outDir / "settings.gradle", applyTokens(TPL_SETTINGS_GRADLE, cfg));
    writeTextFile(outDir / "gradle.properties", applyTokens(TPL_GRADLE_PROPERTIES, cfg));
    writeTextFile(outDir / "app" / "build.gradle", applyTokens(TPL_APP_BUILD_GRADLE, cfg));
    writeTextFile(outDir / "prepare_assets.py", TPL_PREPARE_ASSETS_PY);
    std::cout << "[OK] File Gradle & prepare_assets.py dibuat.\n";

    // 2. AndroidManifest & Resources XML
    writeTextFile(appMain / "AndroidManifest.xml", applyTokens(TPL_ANDROID_MANIFEST, cfg));
    writeTextFile(resDir / "values" / "strings.xml", applyTokens(TPL_STRINGS_XML, cfg));
    writeTextFile(resDir / "values" / "colors.xml", TPL_COLORS_XML);
    writeTextFile(resDir / "values" / "styles.xml", TPL_STYLES_XML);
    writeTextFile(resDir / "drawable" / "bg_orange_gradient.xml", TPL_BG_ORANGE_GRADIENT);
    writeTextFile(resDir / "drawable" / "splash_window_bg.xml", TPL_SPLASH_WINDOW_BG);
    writeTextFile(resDir / "drawable" / "progress_splash.xml", TPL_PROGRESS_SPLASH);
    writeTextFile(resDir / "drawable" / "ic_stat_cbt.xml", TPL_IC_STAT_CBT);
    writeTextFile(resDir / "drawable" / "ic_gear.xml", TPL_IC_GEAR);
    writeTextFile(resDir / "xml" / "network_security_config.xml", TPL_NETWORK_SECURITY_CONFIG);
    writeTextFile(resDir / "mipmap-anydpi-v26" / "ic_launcher.xml", TPL_ADAPTIVE_ICON);
    writeTextFile(resDir / "mipmap-anydpi-v26" / "ic_launcher_round.xml", TPL_ADAPTIVE_ICON);
    std::cout << "[OK] AndroidManifest.xml & resource XML tema oranye dibuat.\n";

    // 3. Java Source Files
    writeTextFile(javaDir / "AppConfig.java", applyTokens(TPL_APP_CONFIG_JAVA, cfg));
    writeTextFile(javaDir / "PrefsManager.java", applyTokens(TPL_PREFS_MANAGER_JAVA, cfg));
    writeTextFile(javaDir / "OfflineDataStore.java", applyTokens(TPL_OFFLINE_DATA_STORE_JAVA, cfg));
    writeTextFile(javaDir / "WebCacheManager.java", applyTokens(TPL_WEB_CACHE_MANAGER_JAVA, cfg));
    writeTextFile(javaDir / "AlarmSoundHelper.java", applyTokens(TPL_ALARM_SOUND_HELPER_JAVA, cfg));
    writeTextFile(javaDir / "NotificationHelper.java", applyTokens(TPL_NOTIFICATION_HELPER_JAVA, cfg));
    writeTextFile(javaDir / "LiveEventAnalyzer.java", applyTokens(getLiveEventAnalyzerJava(), cfg));
    writeTextFile(javaDir / "ProctorMonitorService.java", applyTokens(TPL_MONITOR_SERVICE_JAVA, cfg));
    writeTextFile(javaDir / "NotificationActionReceiver.java", applyTokens(TPL_RECEIVERS_JAVA, cfg));
    writeTextFile(javaDir / "BootReceiver.java", applyTokens(TPL_BOOT_RECEIVER_JAVA, cfg));
    writeTextFile(javaDir / "SettingsDialogHelper.java", applyTokens(getSettingsDialogJava(), cfg));
    writeTextFile(javaDir / "MainActivity.java", applyTokens(getMainActivityJava(), cfg));
    std::cout << "[OK] 12 file Java (Offline Storage, Auto-Sync, Alarm Custom, Ujian Selesai, Service) dibuat.\n";

    // 4. Salin Ikon (hemat ukuran: cukup xxxhdpi + adaptive fg + large icon, lalu prepare_assets.py merender density kecil)
    fs::path icoSrc(cfg.iconPath);
    if (fs::exists(icoSrc) && fs::is_regular_file(icoSrc)) {
        copyBinaryFile(icoSrc, resDir / "mipmap-xxxhdpi" / "ic_launcher.png");
        copyBinaryFile(icoSrc, resDir / "mipmap-xxxhdpi" / "ic_launcher_round.png");
        copyBinaryFile(icoSrc, resDir / "drawable-nodpi" / "ic_launcher_fg.png");
        copyBinaryFile(icoSrc, resDir / "drawable-nodpi" / "app_logo.png");
        std::cout << "[OK] Ikon dipasang dari " << icoSrc.string()
                  << " (" << inspectPngInfo(icoSrc) << ").\n";
    } else {
        writeTextFile(resDir / "mipmap-anydpi" / "ic_launcher.xml", TPL_IC_STAT_CBT);
        writeTextFile(resDir / "mipmap-anydpi" / "ic_launcher_round.xml", TPL_IC_STAT_CBT);
        writeTextFile(resDir / "drawable" / "ic_launcher_fg.xml", TPL_IC_STAT_CBT);
        writeTextFile(resDir / "drawable" / "app_logo.xml", TPL_IC_STAT_CBT);
        std::cout << "[WARN] File ikon '" << cfg.iconPath
                  << "' belum ditemukan — memakai ikon vektor cadangan.\n";
    }

    // 5. Salin Splash Screen (splash.png)
    fs::path splashSrc(cfg.splashPath);
    if (fs::exists(splashSrc) && fs::is_regular_file(splashSrc)) {
        copyBinaryFile(splashSrc, resDir / "drawable-nodpi" / "splash_bg.png");
        std::cout << "[OK] Splash screen dipasang dari " << splashSrc.string()
                  << " (" << inspectPngInfo(splashSrc) << ").\n";
    } else {
        writeTextFile(resDir / "drawable" / "splash_bg.xml", TPL_BG_ORANGE_GRADIENT);
        std::cout << "[WARN] File splash '" << cfg.splashPath
                  << "' belum ditemukan — memakai gradien oranye cadangan.\n";
    }

    // 6. Salin pengawas.html ke assets sebagai seed awal internal storage
    fs::path htmlSrc(cfg.htmlPath);
    if (fs::exists(htmlSrc) && fs::is_regular_file(htmlSrc)) {
        copyBinaryFile(htmlSrc, assetsDir / "pengawas.html");
        std::cout << "[OK] pengawas.html dimasukkan ke assets ("
                  << (fs::file_size(htmlSrc) / 1024) << " KB).\n";
    } else {
        writeTextFile(assetsDir / "pengawas.html", applyTokens(TPL_FALLBACK_HTML, cfg));
        std::cout << "[WARN] File '" << cfg.htmlPath
                  << "' belum ditemukan — memakai halaman auto-sync cadangan.\n";
    }

    // 7. Buat Workflow GitHub Actions 1-Step & .gitignore
    if (cfg.generateWorkflow) {
        writeTextFile(cfg.workflowPath, applyTokens(TPL_GITHUB_WORKFLOW, cfg));
        if (!fs::exists(".gitignore")) {
            writeTextFile(".gitignore", TPL_GITIGNORE);
        }
        std::cout << "[OK] Workflow GitHub Actions dibuat di " << cfg.workflowPath << "\n";
    }

    std::cout << "==========================================================\n";
    std::cout << "  SELESAI! Proyek siap di-build menjadi APK di GitHub.\n";
    std::cout << "  Langkah push ke GitHub (cukup 5 file saja, JANGAN upload android_project/):\n";
    std::cout << "    cbt_pengawas_apk_generator.cpp, ico.png, splash.png,\n";
    std::cout << "    pengawas.html, dan .github/workflows/main.yml\n";
    std::cout << "==========================================================\n\n";
}

// ============================================================================
// 6. PARSER ARGUMEN CLI & ENTRY POINT
// ============================================================================
void printHelp() {
    std::cout << "Penggunaan: ./apk_gen [opsi]\n\n"
              << "Opsi:\n"
              << "  --output <dir>        Folder output proyek Android (default: android_project)\n"
              << "  --no-workflow         Jangan tulis ulang .github/workflows/build-apk.yml\n"
              << "  --app-name <nama>     Nama aplikasi (default: CBT-Pengawas)\n"
              << "  --package <pkg>       Application ID (default: id.sch.sman1tamansari.cbtpengawas)\n"
              << "  --url <url>           URL server pengawas\n"
              << "  --version-name <ver>  Version name APK (default: 1.0.0)\n"
              << "  --version-code <num>  Version code APK (default: 1)\n"
              << "  --icon <file>         Path ikon PNG (default: ico.png)\n"
              << "  --splash <file>       Path splash PNG (default: splash.png)\n"
              << "  --html <file>         Path file pengawas.html (default: pengawas.html)\n"
              << "  --help                Tampilkan bantuan ini\n";
}

int main(int argc, char* argv[]) {
    try {
        GeneratorConfig cfg;
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            auto nextVal = [&](const std::string& flag) -> std::string {
                if (i + 1 >= argc) {
                    throw std::runtime_error("Argumen " + flag + " membutuhkan nilai.");
                }
                return argv[++i];
            };

            if (arg == "--help" || arg == "-h") {
                printHelp();
                return 0;
            } else if (arg == "--output") {
                cfg.outputDir = nextVal(arg);
            } else if (arg == "--no-workflow") {
                cfg.generateWorkflow = false;
            } else if (arg == "--app-name") {
                cfg.appName = nextVal(arg);
            } else if (arg == "--package") {
                cfg.packageName = nextVal(arg);
            } else if (arg == "--url") {
                cfg.serverUrl = nextVal(arg);
            } else if (arg == "--version-name") {
                cfg.versionName = nextVal(arg);
            } else if (arg == "--version-code") {
                cfg.versionCode = std::stoi(nextVal(arg));
            } else if (arg == "--icon") {
                cfg.iconPath = nextVal(arg);
            } else if (arg == "--splash") {
                cfg.splashPath = nextVal(arg);
            } else if (arg == "--html") {
                cfg.htmlPath = nextVal(arg);
            } else {
                throw std::runtime_error("Opsi tidak dikenal: " + arg);
            }
        }

        generateProject(cfg);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "[ERROR] " << ex.what() << "\n";
        return 1;
    }
}