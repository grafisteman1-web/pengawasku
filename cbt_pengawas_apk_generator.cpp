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
 *   4. Notifikasi Ponsel & Getar Perangkat (Foreground + Background Service):
 *      -> Pelanggaran 1x atau lebih (ambang batas, ulangi/tidak, pola getar,
 *         alert siswa terkunci/suspended — semuanya bisa diatur).
 *      -> Token Ujian Baru (plus tombol aksi cepat "Salin Token" di notif).
 *      -> Ujian Akan Dimulai (waktu pengingat X menit sebelumnya bisa diatur,
 *         plus opsi notif tepat saat ujian mulai).
 *      -> Bonus: Notifikasi Permintaan Tukar Ruang & Sesi antar-pengawas.
 *   5. Panel Pengaturan Native Lengkap (tombol gear mengambang & dari notif):
 *      -> Semua notifikasi, getar, suara, pola getar, interval polling,
 *         threshold pelanggaran, menit pengingat, URL server, dan manajemen
 *         cache pengawas.html dapat diatur langsung oleh pengawas di ponsel.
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

      - name: Optimasi resolusi Ikon & Splash Screen
        run: |
          cd android_project
          python3 prepare_assets.py .. || true

      - name: Setup Java 17 (Temurin)
        uses: actions/setup-java@v4
        with:
          distribution: 'temurin'
          java-version: '17'

      - name: Setup Android SDK
        uses: android-actions/setup-android@v3

      - name: Install Platform 34 & Build-Tools 34.0.0
        run: |
          yes | sdkmanager --licenses > /dev/null 2>&1 || true
          sdkmanager "platforms;android-34" "build-tools;34.0.0"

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
            - Cache Lokal `pengawas.html` + Auto-Update saat terkoneksi
            - Notifikasi & Getar untuk Pelanggaran, Token Baru, dan Ujian Akan Dimulai (dapat diatur di dalam aplikasi)
          files: {{APP_NAME}}-v{{VERSION_NAME}}.apk
)CBTGEN";

const char* TPL_PREPARE_ASSETS_PY = R"CBTGEN(#!/usr/bin/env python3
"""
Helper opsional untuk merender multi-density launcher icon (mdpi..xxxhdpi),
adaptive icon foreground (safe-zone padding agar tidak terpotong di Android 8-15),
dan mengoptimalkan splash.png tanpa mengurangi ketajaman.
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
        # Crop pinggiran transparan berlebih agar ikon tampil proporsional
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

        # Adaptive icon foreground (432x432 dengan safe zone 62%)
        nodpi_dir = os.path.join(res_dir, "drawable-nodpi")
        os.makedirs(nodpi_dir, exist_ok=True)
        fg = Image.new("RGBA", (432, 432), (0, 0, 0, 0))
        scaled = src.copy()
        scaled.thumbnail((272, 272), Image.Resampling.LANCZOS)
        fg.alpha_composite(scaled, ((432 - scaled.width) // 2, (432 - scaled.height) // 2))
        fg.save(os.path.join(nodpi_dir, "ic_launcher_fg.png"), "PNG", optimize=True)

        # Large icon untuk notifikasi Android
        notif = make_square_icon(src, 256, pad_ratio=0.08, circular=False)
        notif.save(os.path.join(nodpi_dir, "app_logo.png"), "PNG", optimize=True)
        print("[OK] Ikon multi-density, adaptive foreground, dan app_logo.png selesai dirender.")
    except Exception as e:
        print(f"[WARN] Gagal memproses ico.png dengan Pillow: {e}")

if os.path.isfile(splash_path):
    try:
        sp = Image.open(splash_path).convert("RGBA")
        # Batasi lebar maks 1200px agar ukuran APK tetap ramping namun sangat tajam
        if sp.width > 1200:
            ratio = 1200.0 / sp.width
            sp = sp.resize((1200, int(sp.height * ratio)), Image.Resampling.LANCZOS)
        nodpi_dir = os.path.join(res_dir, "drawable-nodpi")
        os.makedirs(nodpi_dir, exist_ok=True)
        sp.save(os.path.join(nodpi_dir, "splash_bg.png"), "PNG", optimize=True)
        print("[OK] splash_bg.png selesai dioptimasi.")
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

    public static final String CHANNEL_VIOLATION = "cbt_violation_v1";
    public static final String CHANNEL_TOKEN = "cbt_token_v1";
    public static final String CHANNEL_EXAM_START = "cbt_exam_start_v1";
    public static final String CHANNEL_SWAP = "cbt_swap_v1";
    public static final String CHANNEL_SERVICE = "cbt_service_v1";

    public static final int NOTIF_SERVICE_ID = 1001;
    public static final int NOTIF_TOKEN_ID = 2001;
    public static final int NOTIF_UPDATE_ID = 2002;
    public static final int NOTIF_SWAP_ID = 2003;

    public static final String ACTION_COPY_TOKEN = "{{PACKAGE_NAME}}.ACTION_COPY_TOKEN";
    public static final String ACTION_RELOAD_SETTINGS = "{{PACKAGE_NAME}}.ACTION_RELOAD_SETTINGS";
    public static final String ACTION_SESSION_EXPIRED = "{{PACKAGE_NAME}}.ACTION_SESSION_EXPIRED";
    public static final String EXTRA_TOKEN_VALUE = "token_value";
    public static final String EXTRA_OPEN_SETTINGS = "open_settings";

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

    public boolean isShowFloatingSettingsBtn() { return sp.getBoolean("show_floating_btn", true); }
    public void setShowFloatingSettingsBtn(boolean v) { sp.edit().putBoolean("show_floating_btn", v).apply(); }

    // ---- Notifikasi Pelanggaran ----
    public boolean isNotifViolationEnabled() { return sp.getBoolean("notif_violation", true); }
    public void setNotifViolationEnabled(boolean v) { sp.edit().putBoolean("notif_violation", v).apply(); }

    public boolean isVibrateViolationEnabled() { return sp.getBoolean("vibrate_violation", true); }
    public void setVibrateViolationEnabled(boolean v) { sp.edit().putBoolean("vibrate_violation", v).apply(); }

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

    public int getTokenVibratePattern() { return sp.getInt("token_vib_pat", 1); }
    public void setTokenVibratePattern(int v) { sp.edit().putInt("token_vib_pat", v).apply(); }

    // ---- Notifikasi Ujian Akan Mulai ----
    public boolean isNotifExamStartEnabled() { return sp.getBoolean("notif_exam_start", true); }
    public void setNotifExamStartEnabled(boolean v) { sp.edit().putBoolean("notif_exam_start", v).apply(); }

    public boolean isVibrateExamStartEnabled() { return sp.getBoolean("vibrate_exam_start", true); }
    public void setVibrateExamStartEnabled(boolean v) { sp.edit().putBoolean("vibrate_exam_start", v).apply(); }

    public int getExamStartLeadMinutes() { return Math.max(1, Math.min(120, sp.getInt("exam_start_lead_min", 10))); }
    public void setExamStartLeadMinutes(int m) { sp.edit().putInt("exam_start_lead_min", Math.max(1, Math.min(120, m))).apply(); }

    public boolean isNotifExamNowEnabled() { return sp.getBoolean("notif_exam_now", true); }
    public void setNotifExamNowEnabled(boolean v) { sp.edit().putBoolean("notif_exam_now", v).apply(); }

    public int getExamStartVibratePattern() { return sp.getInt("exam_start_vib_pat", 2); }
    public void setExamStartVibratePattern(int v) { sp.edit().putInt("exam_start_vib_pat", v).apply(); }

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

    // ---- Posisi Tombol Gear Mengambang ----
    public float getFloatingBtnX() { return sp.getFloat("float_btn_x", -1f); }
    public float getFloatingBtnY() { return sp.getFloat("float_btn_y", -1f); }
    public void setFloatingBtnPos(float x, float y) {
        sp.edit().putFloat("float_btn_x", x).putFloat("float_btn_y", y).apply();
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
            conn.setConnectTimeout(6000);
            conn.setReadTimeout(12000);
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

            String newHash = sha256Hex(downloaded);
            String oldHash = prefs.getCachedHtmlHash();
            String newEtag = conn.getHeaderField("ETag") != null ? conn.getHeaderField("ETag") : "";
            String newLastMod = conn.getHeaderField("Last-Modified") != null ? conn.getHeaderField("Last-Modified") : "";

            if (!newHash.equals(oldHash) || !getCacheFile(ctx).exists()) {
                saveAtomic(ctx, downloaded, "server_auto", newEtag, newLastMod);
                return new UpdateResult(
                        UpdateStatus.UPDATED,
                        "Pembaruan pengawas.html berhasil disimpan ke storage!",
                        downloaded.length,
                        shortSha(newHash)
                );
            }

            // Simpan ETag/Last-Modified terbaru bila sebelumnya kosong
            if (!newEtag.isEmpty()) prefs.setCachedHtmlEtag(newEtag);
            if (!newLastMod.isEmpty()) prefs.setCachedHtmlLastMod(newLastMod);
            return new UpdateResult(
                    UpdateStatus.ALREADY_LATEST,
                    "pengawas.html sudah sama dengan server.",
                    downloaded.length,
                    shortSha(newHash)
            );
        } catch (Exception e) {
            return new UpdateResult(
                    UpdateStatus.OFFLINE_OR_ERROR,
                    "Offline / belum terhubung ke server — memakai cache lokal.",
                    getCacheFile(ctx).length(),
                    shortSha(prefs.getCachedHtmlHash())
            );
        } finally {
            if (conn != null) conn.disconnect();
        }
    }

    /** Ping ringan server untuk status loading splash screen. */
    public static boolean pingServer(Context ctx) {
        PrefsManager prefs = new PrefsManager(ctx);
        HttpURLConnection conn = null;
        try {
            URL url = new URL(AppConfig.apiUrl(prefs.getServerUrl(), "/api/branding"));
            conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("GET");
            conn.setConnectTimeout(4000);
            conn.setReadTimeout(4500);
            conn.setUseCaches(false);
            int code = conn.getResponseCode();
            return code >= 200 && code < 500;
        } catch (Exception e) {
            return false;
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
                + "try{var s=(window.AndroidBridge&&window.AndroidBridge.getSavedSessionJson)?window.AndroidBridge.getSavedSessionJson():'';"
                + "if(s&&!sessionStorage.getItem('exambrow_proctor_session')){sessionStorage.setItem('exambrow_proctor_session',s);}}catch(e){}"
                + "try{var oS=Storage.prototype.setItem,oR=Storage.prototype.removeItem;"
                + "Storage.prototype.setItem=function(k,v){oS.call(this,k,v);"
                + "if(this===window.sessionStorage&&k==='exambrow_proctor_session'){try{window.AndroidBridge&&window.AndroidBridge.onSessionChanged(String(v||''));}catch(e){}}};"
                + "Storage.prototype.removeItem=function(k){oR.call(this,k);"
                + "if(this===window.sessionStorage&&k==='exambrow_proctor_session'){try{window.AndroidBridge&&window.AndroidBridge.onSessionChanged('');}catch(e){}}};}catch(e){}"
                + "try{if(window.fetch){var oF=window.fetch.bind(window);"
                + "window.fetch=function(inp,ini){var u=typeof inp==='string'?inp:(inp&&inp.url?inp.url:'');"
                + "return oF(inp,ini).then(function(r){try{if(u.indexOf('/api/proctor/live')!==-1){"
                + "if(r.status===401){try{window.AndroidBridge&&window.AndroidBridge.onSessionChanged('');}catch(e){}}"
                + "else if(r.ok){r.clone().text().then(function(t){try{window.AndroidBridge&&window.AndroidBridge.onLivePayload(t);}catch(e){}}).catch(function(){});}"
                + "}}catch(e){}return r;});};}}catch(e){}"
                + "try{var oP=window.print?window.print.bind(window):null;"
                + "window.print=function(){if(window.AndroidBridge&&window.AndroidBridge.printCurrentPage){window.AndroidBridge.printCurrentPage();}else if(oP){oP();}};}catch(e){}"
                + "try{if(navigator.clipboard&&navigator.clipboard.writeText){var oW=navigator.clipboard.writeText.bind(navigator.clipboard);"
                + "navigator.clipboard.writeText=function(t){return oW(t).catch(function(){if(window.AndroidBridge&&window.AndroidBridge.copyToClipboard){window.AndroidBridge.copyToClipboard(String(t||''));}});};}}catch(e){}"
                + "})();</script>";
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
import android.media.RingtoneManager;
import android.net.Uri;
import android.os.Build;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;

/**
 * Pusat pengelolaan Notification Channel (Android 8–15),
 * notifikasi heads-up dengan tombol aksi cepat, serta engine getar kustom.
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

        Uri soundUri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_NOTIFICATION);
        AudioAttributes audioAttr = new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_NOTIFICATION)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                .build();

        // Channel Pelanggaran
        NotificationChannel chViol = new NotificationChannel(
                AppConfig.CHANNEL_VIOLATION, "Pelanggaran Ujian", NotificationManager.IMPORTANCE_HIGH);
        chViol.setDescription("Peringatan saat peserta melakukan pelanggaran 1x atau lebih / terkunci.");
        chViol.enableLights(true);
        chViol.setLightColor(Color.RED);
        chViol.enableVibration(true);
        chViol.setSound(soundUri, audioAttr);
        nm.createNotificationChannel(chViol);

        // Channel Token Baru
        NotificationChannel chTok = new NotificationChannel(
                AppConfig.CHANNEL_TOKEN, "Token Ujian Baru", NotificationManager.IMPORTANCE_HIGH);
        chTok.setDescription("Pemberitahuan saat token ujian mengalami rotasi baru.");
        chTok.enableLights(true);
        chTok.setLightColor(Color.parseColor("#EA580C"));
        chTok.enableVibration(true);
        chTok.setSound(soundUri, audioAttr);
        nm.createNotificationChannel(chTok);

        // Channel Pengingat Ujian Akan Mulai
        NotificationChannel chStart = new NotificationChannel(
                AppConfig.CHANNEL_EXAM_START, "Pengingat Ujian Mulai", NotificationManager.IMPORTANCE_HIGH);
        chStart.setDescription("Pengingat sebelum jadwal sesi/ujian dimulai.");
        chStart.enableLights(true);
        chStart.setLightColor(Color.parseColor("#FACC15"));
        chStart.enableVibration(true);
        chStart.setSound(soundUri, audioAttr);
        nm.createNotificationChannel(chStart);

        // Channel Tukar Ruang / Oper Tugas
        NotificationChannel chSwap = new NotificationChannel(
                AppConfig.CHANNEL_SWAP, "Tukar Ruang & Sesi", NotificationManager.IMPORTANCE_HIGH);
        chSwap.setDescription("Permintaan tukar ruang atau oper tugas dari rekan pengawas.");
        chSwap.enableLights(true);
        chSwap.setLightColor(Color.BLUE);
        chSwap.enableVibration(true);
        chSwap.setSound(soundUri, audioAttr);
        nm.createNotificationChannel(chSwap);

        // Channel Foreground Service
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
        if (openSettings) {
            intent.putExtra(AppConfig.EXTRA_OPEN_SETTINGS, true);
        }
        int flags = PendingIntent.FLAG_UPDATE_CURRENT;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            flags |= PendingIntent.FLAG_IMMUTABLE;
        }
        return PendingIntent.getActivity(ctx, reqCode, intent, flags);
    }

    private static Notification.Builder baseBuilder(Context ctx, String channelId, String title, String body, int reqCode) {
        ensureChannels(ctx);
        PrefsManager prefs = new PrefsManager(ctx);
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
            if (prefs.isNotifSoundEnabled()) {
                //noinspection deprecation
                b.setSound(RingtoneManager.getDefaultUri(RingtoneManager.TYPE_NOTIFICATION));
            }
        } else if (!prefs.isNotifSoundEnabled()) {
            b.setOnlyAlertOnce(true);
        }
        return b;
    }

    private static void dispatch(Context ctx, int id, Notification notif) {
        try {
            NotificationManager nm = (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null) nm.notify(id, notif);
        } catch (SecurityException ignored) {
            // Izin POST_NOTIFICATIONS belum diberikan di Android 13+
        } catch (Exception ignored) {}
    }

    public static void notifyViolation(Context ctx, int notifId, String title, String body,
                                       boolean shouldVibrate, int patternId) {
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_VIOLATION, title, body, notifId);
        b.setColor(Color.parseColor("#DC2626"));
        dispatch(ctx, notifId, b.build());
        if (shouldVibrate) vibrateDevice(ctx, patternId);
    }

    public static void notifyToken(Context ctx, String token, int rotateMinutes,
                                   boolean shouldVibrate, int patternId) {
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

        dispatch(ctx, AppConfig.NOTIF_TOKEN_ID, b.build());
        if (shouldVibrate) vibrateDevice(ctx, patternId);
    }

    public static void notifyExamStart(Context ctx, int notifId, String title, String body,
                                       boolean shouldVibrate, int patternId) {
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_EXAM_START, title, body, notifId);
        b.setColor(Color.parseColor("#D97706"));
        dispatch(ctx, notifId, b.build());
        if (shouldVibrate) vibrateDevice(ctx, patternId);
    }

    public static void notifySwap(Context ctx, int count) {
        String title = "Permintaan Tukar Ruang Masuk";
        String body = "Ada " + count + " permintaan Tukar Ruang / Oper Tugas menunggu persetujuan Anda.";
        Notification.Builder b = baseBuilder(ctx, AppConfig.CHANNEL_SWAP, title, body, AppConfig.NOTIF_SWAP_ID);
        b.setColor(Color.parseColor("#2563EB"));
        dispatch(ctx, AppConfig.NOTIF_SWAP_ID, b.build());
        vibrateDevice(ctx, 1);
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

const char* TPL_LIVE_EVENT_ANALYZER_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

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
 *
 * Thread-safe & melakukan deduplikasi persisten agar notifikasi tidak dobel.
 */
public class LiveEventAnalyzer {

    private static final Object LOCK = new Object();

    public static void analyze(Context ctx, String jsonPayload) {
        if (jsonPayload == null || jsonPayload.trim().isEmpty()) return;
        synchronized (LOCK) {
            try {
                JSONObject root = new JSONObject(jsonPayload);
                // Jika respon delta "changed: false", cukup periksa token & lewati array kosong
                boolean changed = root.optBoolean("changed", true);
                PrefsManager prefs = new PrefsManager(ctx);

                // 1. CEK TOKEN UJIAN BARU
                checkTokenChange(ctx, prefs, root.optJSONObject("tokenInfo"));

                // 2. CEK PERMINTAAN TUKAR RUANG / OPER TUGAS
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
                    // 3. CEK PELANGGARAN (>= threshold yang diatur pengguna)
                    checkViolations(ctx, prefs, root.optJSONArray("sessions"));

                    // 4. CEK PENGINGAT UJIAN AKAN MULAI
                    checkUpcomingExams(ctx, prefs, root.optJSONObject("roomScope"),
                            root.optJSONArray("examsMeta"), nowMs);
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
            if (prefs.isNotifTokenEnabled()) {
                NotificationHelper.notifyToken(
                        ctx, newTok, rotMin,
                        prefs.isVibrateTokenEnabled(),
                        prefs.getTokenVibratePattern()
                );
            } else if (prefs.isVibrateTokenEnabled()) {
                NotificationHelper.vibrateDevice(ctx, prefs.getTokenVibratePattern());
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

            // Cek siswa baru terkunci (SUSPENDED)
            if (isSusp && !wasSusp && suspOn) {
                String title = "Siswa Terkunci Pelanggaran!";
                String body = nama + " (" + kelas + ") • " + mapel + " • " + viol + "x pelanggaran. Log: " + lastLog;
                if (notifOn) {
                    NotificationHelper.notifyViolation(ctx, Math.abs(key.hashCode()) % 80000 + 5000,
                            title, body, vibOn && firedCount == 0, vibPat);
                } else if (vibOn && firedCount == 0) {
                    NotificationHelper.vibrateDevice(ctx, vibPat);
                }
                firedCount++;
            } else if (viol >= threshold) {
                boolean shouldAlert = repeatOnInc ? (viol > prevViol) : (prevViol < threshold);
                if (shouldAlert) {
                    String title = "Pelanggaran Terdeteksi (" + viol + "x)";
                    String body = nama + " (" + kelas + ") • " + mapel + "\nCatatan: " + lastLog;
                    if (notifOn) {
                        NotificationHelper.notifyViolation(ctx, Math.abs(key.hashCode()) % 80000 + 5000,
                                title, body, vibOn && firedCount == 0, vibPat);
                    } else if (vibOn && firedCount == 0) {
                        NotificationHelper.vibrateDevice(ctx, vibPat);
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
                NotificationHelper.notifyViolation(ctx, 4999, title, body, vibOn, vibPat);
            } else if (vibOn) {
                NotificationHelper.vibrateDevice(ctx, vibPat);
            }
        }

        // Batasi ukuran map agar SharedPreferences tetap ramping
        trimIntMap(violMap, 400);
        trimBoolMap(suspMap, 400);
        prefs.setNotifiedViolationsJson(saveIntMap(violMap));
        prefs.setNotifiedSuspendedJson(saveBoolMap(suspMap));
    }
)CBTGEN" R"CBTGEN(
    private static void checkUpcomingExams(Context ctx, PrefsManager prefs,
                                           JSONObject roomScope, JSONArray examsMeta, long nowMs) {
        if (!prefs.isNotifExamStartEnabled() && !prefs.isVibrateExamStartEnabled()) return;

        int leadMin = prefs.getExamStartLeadMinutes();
        long leadSec = leadMin * 60L;
        boolean notifOn = prefs.isNotifExamStartEnabled();
        boolean vibOn = prefs.isVibrateExamStartEnabled();
        boolean nowOn = prefs.isNotifExamNowEnabled();
        int vibPat = prefs.getExamStartVibratePattern();

        Map<String, Boolean> notifiedMap = loadBoolMap(prefs.getNotifiedExamStartsJson());
        List<SlotCandidate> candidates = new ArrayList<>();
        Set<String> seenSlotKeys = new HashSet<>();

        // Sumber 1: Jadwal ruang mengawas pribadi hari ini (paling akurat untuk pengawas)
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

        // Sumber 2: Jadwal paket soal (berguna untuk Admin atau pengawas tanpa batas ruang)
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

            // Pengingat X menit sebelum mulai
            String soonKey = "SOON|" + c.key + "|" + leadMin;
            if (diffSec > 0 && diffSec <= leadSec && !Boolean.TRUE.equals(notifiedMap.get(soonKey))) {
                long minsLeft = Math.max(1, (long) Math.ceil(diffSec / 60.0));
                String title = c.labelPrefix + " (" + minsLeft + " menit lagi)";
                String body = c.description + "\nSegera bersiap untuk membuka pemantauan ruang.";
                int nid = Math.abs(soonKey.hashCode()) % 50000 + 86000;
                if (notifOn) {
                    NotificationHelper.notifyExamStart(ctx, nid, title, body, vibOn, vibPat);
                } else if (vibOn) {
                    NotificationHelper.vibrateDevice(ctx, vibPat);
                }
                notifiedMap.put(soonKey, true);
                changed = true;
            }

            // Notif tepat saat waktu mulai tiba (jendela -90..0 detik)
            String nowKey = "NOW|" + c.key;
            if (nowOn && diffSec <= 0 && diffSec >= -90 && !Boolean.TRUE.equals(notifiedMap.get(nowKey))) {
                String title = "Ujian Dimulai Sekarang!";
                String body = c.description + "\nWaktu ujian telah memasuki jam mulai.";
                int nid = Math.abs(nowKey.hashCode()) % 50000 + 86000;
                if (notifOn) {
                    NotificationHelper.notifyExamStart(ctx, nid, title, body, vibOn, vibPat);
                } else if (vibOn) {
                    NotificationHelper.vibrateDevice(ctx, vibPat);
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

        // Auto-cek pembaruan pengawas.html setiap 10 menit di latar belakang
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

            LiveEventAnalyzer.analyze(this, sb.toString());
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
 * Menangani tombol aksi cepat "Salin Token" langsung dari notifikasi ponsel.
 */
public class NotificationActionReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null) return;
        if (AppConfig.ACTION_COPY_TOKEN.equals(intent.getAction())) {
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

const char* TPL_SETTINGS_DIALOG_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.text.InputType;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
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
 * Semua parameter notifikasi, getar, pengingat ujian, server & cache HTML
 * dapat diatur langsung dari ponsel.
 */
public class SettingsDialogHelper {

    public interface Callbacks {
        void onSettingsSaved();
        void onRequestCheckUpdate();
        void onRequestManualUploadHtml();
        void onRequestResetAssetHtml();
        void onRequestReloadWebView();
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

        // Header informasi
        TextView hdrSub = new TextView(act);
        hdrSub.setText("Atur notifikasi, getar perangkat, pengingat ujian, dan penyimpanan lokal pengawas.html.");
        hdrSub.setTextSize(12.5f);
        hdrSub.setTextColor(Color.parseColor("#475569"));
        hdrSub.setPadding(0, 0, 0, dp(act, 10));
        root.addView(hdrSub);

        // ----- KARTU 1: NOTIFIKASI PELANGGARAN -----
        LinearLayout cardViol = makeCard(act, "1. Notifikasi & Getar Pelanggaran");
        CheckBox cbViolNotif = makeCheck(act, "Aktifkan Notifikasi Pelanggaran", prefs.isNotifViolationEnabled());
        CheckBox cbViolVib = makeCheck(act, "Aktifkan Getar Perangkat", prefs.isVibrateViolationEnabled());
        CheckBox cbViolRepeat = makeCheck(act, "Ulangi notif tiap jumlah pelanggaran bertambah", prefs.isRepeatOnViolationIncrease());
        CheckBox cbSusp = makeCheck(act, "Notifikasi darurat jika siswa terkunci (Suspended)", prefs.isNotifSuspendedEnabled());
        CheckBox cbExisting = makeCheck(act, "Ringkas pelanggaran lama saat pertama login", prefs.isAlertExistingOnLogin());
        EditText etViolThreshold = makeNumberInput(act, prefs.getViolationThreshold());
        Spinner spViolPat = makePatternSpinner(act, prefs.getViolationVibratePattern());
        Button btnTestViol = makeSmallButton(act, "Tes Notifikasi & Getar Pelanggaran",
                Color.parseColor("#FEE2E2"), Color.parseColor("#B91C1C"));
        btnTestViol.setOnClickListener(v -> {
            NotificationHelper.notifyViolation(act, 9101,
                    "Tes Pelanggaran (" + parseIntSafe(etViolThreshold.getText().toString(), 1, 1, 10) + "x)",
                    "Contoh siswa XII IPA 1 • Matematika • Log: Keluar dari Web",
                    cbViolVib.isChecked(), spViolPat.getSelectedItemPosition());
            Toast.makeText(act, "Tes peringatan pelanggaran dikirim!", Toast.LENGTH_SHORT).show();
        });
        cardViol.addView(cbViolNotif);
        cardViol.addView(cbViolVib);
        cardViol.addView(cbViolRepeat);
        cardViol.addView(cbSusp);
        cardViol.addView(cbExisting);
        cardViol.addView(makeLabel(act, "Minimal Jumlah Pelanggaran (default: 1x):"));
        cardViol.addView(etViolThreshold);
        cardViol.addView(makeLabel(act, "Pola Getar Pelanggaran:"));
        cardViol.addView(spViolPat);
        cardViol.addView(btnTestViol);
        root.addView(cardViol);

        // ----- KARTU 2: NOTIFIKASI TOKEN BARU -----
        LinearLayout cardTok = makeCard(act, "2. Notifikasi & Getar Token Baru");
        CheckBox cbTokNotif = makeCheck(act, "Aktifkan Notifikasi Saat Token Baru Muncul", prefs.isNotifTokenEnabled());
        CheckBox cbTokVib = makeCheck(act, "Aktifkan Getar Saat Token Berganti", prefs.isVibrateTokenEnabled());
        Spinner spTokPat = makePatternSpinner(act, prefs.getTokenVibratePattern());
        Button btnTestTok = makeSmallButton(act, "Tes Notifikasi & Getar Token Baru",
                Color.parseColor("#FFEDD5"), Color.parseColor("#C2410C"));
        btnTestTok.setOnClickListener(v -> {
            NotificationHelper.notifyToken(act, "EXB999", 15,
                    cbTokVib.isChecked(), spTokPat.getSelectedItemPosition());
            Toast.makeText(act, "Tes token baru dikirim!", Toast.LENGTH_SHORT).show();
        });
        cardTok.addView(cbTokNotif);
        cardTok.addView(cbTokVib);
        cardTok.addView(makeLabel(act, "Pola Getar Token:"));
        cardTok.addView(spTokPat);
        cardTok.addView(btnTestTok);
        root.addView(cardTok);
)CBTGEN" R"CBTGEN(
        // ----- KARTU 3: PENGINGAT UJIAN AKAN MULAI -----
        LinearLayout cardStart = makeCard(act, "3. Pengingat Ujian Akan Dimulai");
        CheckBox cbStartNotif = makeCheck(act, "Aktifkan Notifikasi Ujian Akan Mulai", prefs.isNotifExamStartEnabled());
        CheckBox cbStartVib = makeCheck(act, "Aktifkan Getar Pengingat Ujian", prefs.isVibrateExamStartEnabled());
        CheckBox cbStartNow = makeCheck(act, "Notifikasi tepat saat jam mulai tiba", prefs.isNotifExamNowEnabled());
        EditText etLeadMin = makeNumberInput(act, prefs.getExamStartLeadMinutes());
        Spinner spStartPat = makePatternSpinner(act, prefs.getExamStartVibratePattern());
        Button btnTestStart = makeSmallButton(act, "Tes Notifikasi & Getar Ujian Mulai",
                Color.parseColor("#FEF3C7"), Color.parseColor("#92400E"));
        btnTestStart.setOnClickListener(v -> {
            int m = parseIntSafe(etLeadMin.getText().toString(), 10, 1, 120);
            NotificationHelper.notifyExamStart(act, 9103,
                    "Ujian Akan Dimulai (" + m + " menit lagi)",
                    "Ruang 01 • Sesi 1 (07:30–09:00) • Segera bersiap memantau.",
                    cbStartVib.isChecked(), spStartPat.getSelectedItemPosition());
            Toast.makeText(act, "Tes pengingat ujian dikirim!", Toast.LENGTH_SHORT).show();
        });
        cardStart.addView(cbStartNotif);
        cardStart.addView(cbStartVib);
        cardStart.addView(cbStartNow);
        cardStart.addView(makeLabel(act, "Ingatkan Berapa Menit Sebelum Mulai (1–120):"));
        cardStart.addView(etLeadMin);
        cardStart.addView(makeLabel(act, "Pola Getar Pengingat:"));
        cardStart.addView(spStartPat);
        cardStart.addView(btnTestStart);
        root.addView(cardStart);

        // ----- KARTU 4: PEMANTAUAN UMUM -----
        LinearLayout cardGen = makeCard(act, "4. Pemantauan & Tampilan");
        CheckBox cbBg = makeCheck(act, "Pantau terus di latar belakang (walau diminimize)", prefs.isBgServiceEnabled());
        CheckBox cbSound = makeCheck(act, "Bunyi notifikasi aktif (jika didukung channel OS)", prefs.isNotifSoundEnabled());
        CheckBox cbSwap = makeCheck(act, "Notifikasi Permintaan Tukar Ruang / Oper Tugas", prefs.isNotifSwapEnabled());
        CheckBox cbFloat = makeCheck(act, "Tampilkan tombol gear mengambang di layar", prefs.isShowFloatingSettingsBtn());
        EditText etInterval = makeNumberInput(act, prefs.getPollIntervalSec());
        cardGen.addView(cbBg);
        cardGen.addView(cbSound);
        cardGen.addView(cbSwap);
        cardGen.addView(cbFloat);
        cardGen.addView(makeLabel(act, "Interval Cek Server Latar Belakang (3–60 detik):"));
        cardGen.addView(etInterval);
        root.addView(cardGen);

        // ----- KARTU 5: SERVER & CACHE STORAGE pengawas.html -----
        LinearLayout cardCache = makeCard(act, "5. Server & Storage pengawas.html");
        EditText etServer = new EditText(act);
        etServer.setText(prefs.getServerUrl());
        etServer.setTextSize(12.5f);
        etServer.setSingleLine(true);
        etServer.setTextColor(Color.parseColor("#0F172A"));
        etServer.setBackground(roundedCard(Color.parseColor("#F8FAFC"), Color.parseColor("#CBD5E1"), dp(act, 8)));
        etServer.setPadding(dp(act, 10), dp(act, 7), dp(act, 10), dp(act, 7));

        CheckBox cbAutoUpd = makeCheck(act, "Otomatis update pengawas.html saat terkoneksi", prefs.isAutoUpdateHtml());

        TextView tvCacheInfo = new TextView(act);
        tvCacheInfo.setText(WebCacheManager.formatSummary(act));
        tvCacheInfo.setTextSize(11.5f);
        tvCacheInfo.setTextColor(Color.parseColor("#334155"));
        tvCacheInfo.setBackground(roundedCard(Color.parseColor("#F1F5F9"), Color.TRANSPARENT, dp(act, 8)));
        tvCacheInfo.setPadding(dp(act, 10), dp(act, 8), dp(act, 10), dp(act, 8));

        cardCache.addView(makeLabel(act, "Alamat Server Pengawas:"));
        cardCache.addView(etServer);
        cardCache.addView(cbAutoUpd);
        cardCache.addView(tvCacheInfo);

        AlertDialog dialog = new AlertDialog.Builder(act, android.R.style.Theme_DeviceDefault_Light_Dialog_Alert)
                .setTitle("Pengaturan " + AppConfig.APP_NAME)
                .setView(scroll)
                .setNegativeButton("Tutup", null)
                .setPositiveButton("Simpan Pengaturan", (d, w) -> {
                    prefs.setNotifViolationEnabled(cbViolNotif.isChecked());
                    prefs.setVibrateViolationEnabled(cbViolVib.isChecked());
                    prefs.setRepeatOnViolationIncrease(cbViolRepeat.isChecked());
                    prefs.setNotifSuspendedEnabled(cbSusp.isChecked());
                    prefs.setAlertExistingOnLogin(cbExisting.isChecked());
                    prefs.setViolationThreshold(parseIntSafe(etViolThreshold.getText().toString(), 1, 1, 10));
                    prefs.setViolationVibratePattern(spViolPat.getSelectedItemPosition());

                    prefs.setNotifTokenEnabled(cbTokNotif.isChecked());
                    prefs.setVibrateTokenEnabled(cbTokVib.isChecked());
                    prefs.setTokenVibratePattern(spTokPat.getSelectedItemPosition());

                    prefs.setNotifExamStartEnabled(cbStartNotif.isChecked());
                    prefs.setVibrateExamStartEnabled(cbStartVib.isChecked());
                    prefs.setNotifExamNowEnabled(cbStartNow.isChecked());
                    prefs.setExamStartLeadMinutes(parseIntSafe(etLeadMin.getText().toString(), 10, 1, 120));
                    prefs.setExamStartVibratePattern(spStartPat.getSelectedItemPosition());

                    prefs.setBgServiceEnabled(cbBg.isChecked());
                    prefs.setNotifSoundEnabled(cbSound.isChecked());
                    prefs.setNotifSwapEnabled(cbSwap.isChecked());
                    prefs.setShowFloatingSettingsBtn(cbFloat.isChecked());
                    prefs.setPollIntervalSec(parseIntSafe(etInterval.getText().toString(), 5, 3, 60));

                    String newUrl = etServer.getText().toString().trim();
                    if (!newUrl.isEmpty() && (newUrl.startsWith("http://") || newUrl.startsWith("https://"))) {
                        prefs.setServerUrl(newUrl);
                    }
                    prefs.setAutoUpdateHtml(cbAutoUpd.isChecked());

                    if (cb != null) cb.onSettingsSaved();
                    Toast.makeText(act, "Pengaturan disimpan & diterapkan!", Toast.LENGTH_SHORT).show();
                })
                .create();

        Button btnCheckUpd = makeSmallButton(act, "Cek & Update pengawas.html Sekarang",
                Color.parseColor("#EA580C"), Color.WHITE);
        btnCheckUpd.setOnClickListener(v -> {
            dialog.dismiss();
            if (cb != null) cb.onRequestCheckUpdate();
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

        cardCache.addView(btnCheckUpd);
        cardCache.addView(btnUploadHtml);
        cardCache.addView(btnReloadWeb);
        cardCache.addView(btnResetAsset);
        root.addView(cardCache);

        dialog.show();
    }
}
)CBTGEN";

const char* TPL_MAIN_ACTIVITY_JAVA = R"CBTGEN(package {{PACKAGE_NAME}};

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
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.print.PrintAttributes;
import android.print.PrintDocumentAdapter;
import android.print.PrintManager;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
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
 * Activity utama CBT-Pengawas:
 *  1. Splash Screen (splash.png) + progres loading real-time ke server.
 *  2. WebView dengan storage interception pengawas.html & auto-update online.
 *  3. Bridge JS <-> Native (sesi login, analisis pelanggaran/token/jadwal <1 dtk, cetak PDF).
 *  4. Tombol gear mengambang (draggable) untuk membuka pengaturan notifikasi & getar.
 */
public class MainActivity extends Activity {

    private static final int REQ_WEB_FILE = 2001;
    private static final int REQ_MANUAL_HTML = 2002;
    private static final int REQ_NOTIF_PERM = 2003;

    private PrefsManager prefs;
    private WebView webView;
    private FrameLayout splashOverlay;
    private ProgressBar splashProgress;
    private TextView splashStatus;
    private LinearLayout updateBanner;
    private TextView updateBannerText;
    private ImageView floatingSettingsBtn;

    private final Handler mainHandler = new Handler(Looper.getMainLooper());
    private final ExecutorService bgExecutor = Executors.newSingleThreadExecutor();
    private ConnectivityManager connectivityManager;
    private ConnectivityManager.NetworkCallback networkCallback;
    private BroadcastReceiver expiredReceiver;

    private ValueCallback<Uri[]> webFileCallback;
    private boolean splashDismissed = false;
    private long launchTimeMs = 0L;
    private boolean backPressedOnce = false;
    private boolean isUpdatingNow = false;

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

        // Susun layout utama secara programatik (WebView + Banner Update + Tombol Gear + Splash)
        FrameLayout root = new FrameLayout(this);
        root.setLayoutParams(new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 1. WebView
        webView = new WebView(this);
        webView.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        configureWebView();
        root.addView(webView);

        // 2. Banner Update Otomatis di atas layar (tersembunyi sampai ada versi baru)
        updateBanner = buildUpdateBanner();
        root.addView(updateBanner);

        // 3. Tombol Gear Mengambang (draggable) untuk Pengaturan Notifikasi & Cache
        floatingSettingsBtn = buildFloatingSettingsButton();
        root.addView(floatingSettingsBtn);

        // 4. Splash Screen Fullscreen (splash.png) + Loading Bar ke server
        splashOverlay = buildSplashOverlay();
        root.addView(splashOverlay);

        setContentView(root);

        // Daftar broadcast jika sesi expired di service background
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

        if (getIntent() != null && getIntent().getBooleanExtra(AppConfig.EXTRA_OPEN_SETTINGS, false)) {
            mainHandler.postDelayed(this::openSettingsDialog, 500);
        }
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        if (intent != null && intent.getBooleanExtra(AppConfig.EXTRA_OPEN_SETTINGS, false)) {
            openSettingsDialog();
        }
    }

    private int dp(int val) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, val, getResources().getDisplayMetrics()));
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

        // Terapkan posisi terakhir bila pernah digeser pengguna
        float savedX = prefs.getFloatingBtnX();
        float savedY = prefs.getFloatingBtnY();
        if (savedX >= 0 && savedY >= 0) {
            btn.post(() -> {
                btn.setX(savedX);
                btn.setY(savedY);
            });
        }

        // Dukungan drag bebas + deteksi klik
        final float[] dragState = new float[4]; // dX, dY, downRawX, downRawY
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
)CBTGEN" R"CBTGEN(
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

        // Panel loading tipis tepat di ruang kosong antara subtitle & footer copyright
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

        webView.addJavascriptInterface(new AndroidBridge(), "AndroidBridge");

        webView.setWebViewClient(new WebViewClient() {
            @Override
            public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
                try {
                    if (request != null && "GET".equalsIgnoreCase(request.getMethod())) {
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
        // Timeout pengaman: jangan sampai splash macet bila jaringan lambat/offline
        mainHandler.postDelayed(this::dismissSplashWithMinDelay, 8000);

        bgExecutor.execute(() -> {
            setSplashUi(20, "Menyiapkan penyimpanan lokal pengawas.html...");
            WebCacheManager.ensureSeeded(MainActivity.this);

            setSplashUi(45, "Menghubungkan ke server ExamBrow...");
            boolean online = WebCacheManager.pingServer(MainActivity.this);

            if (online) {
                if (prefs.isAutoUpdateHtml()) {
                    setSplashUi(72, "Memeriksa pembaruan pengawas.html...");
                    WebCacheManager.UpdateResult res = WebCacheManager.checkAndUpdateFromServer(MainActivity.this, false);
                    if (res.status == WebCacheManager.UpdateStatus.UPDATED) {
                        setSplashUi(88, "Pembaruan pengawas.html terpasang!");
                    } else {
                        setSplashUi(88, "Terhubung! Membuka versi terbaru...");
                    }
                } else {
                    setSplashUi(88, "Terhubung ke server! Membuka dashboard...");
                }
            } else {
                setSplashUi(88, "Server belum merespon — memuat cache lokal...");
            }

            runOnUiThread(() -> {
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
)CBTGEN" R"CBTGEN(
    private void registerNetworkWatcher() {
        try {
            connectivityManager = (ConnectivityManager) getSystemService(Context.CONNECTIVITY_SERVICE);
            if (connectivityManager == null) return;
            networkCallback = new ConnectivityManager.NetworkCallback() {
                @Override
                public void onAvailable(Network network) {
                    if (prefs.isAutoUpdateHtml() && !isUpdatingNow) {
                        triggerBackgroundHtmlUpdate(false, false);
                    }
                }
            };
            connectivityManager.registerDefaultNetworkCallback(networkCallback);
        } catch (Exception ignored) {}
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

    private void openSettingsDialog() {
        SettingsDialogHelper.show(this, new SettingsDialogHelper.Callbacks() {
            @Override
            public void onSettingsSaved() {
                floatingSettingsBtn.setVisibility(prefs.isShowFloatingSettingsBtn() ? View.VISIBLE : View.GONE);
                ProctorMonitorService.startOrReload(MainActivity.this);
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
        }
    }

    @Override
    public void onBackPressed() {
        if (webView != null && webView.canGoBack()) {
            webView.goBack();
            return;
        }
        if (backPressedOnce) {
            // Minimize aplikasi agar Foreground Service tetap memantau di latar belakang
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
    writeTextFile(resDir / "mipmap-anydpi-v26" / "ic_launcher.xml", TPL_ADAPTIVE_ICON);
    writeTextFile(resDir / "mipmap-anydpi-v26" / "ic_launcher_round.xml", TPL_ADAPTIVE_ICON);
    std::cout << "[OK] AndroidManifest.xml & resource XML tema oranye dibuat.\n";

    // 3. Java Source Files
    writeTextFile(javaDir / "AppConfig.java", applyTokens(TPL_APP_CONFIG_JAVA, cfg));
    writeTextFile(javaDir / "PrefsManager.java", applyTokens(TPL_PREFS_MANAGER_JAVA, cfg));
    writeTextFile(javaDir / "WebCacheManager.java", applyTokens(TPL_WEB_CACHE_MANAGER_JAVA, cfg));
    writeTextFile(javaDir / "NotificationHelper.java", applyTokens(TPL_NOTIFICATION_HELPER_JAVA, cfg));
    writeTextFile(javaDir / "LiveEventAnalyzer.java", applyTokens(TPL_LIVE_EVENT_ANALYZER_JAVA, cfg));
    writeTextFile(javaDir / "ProctorMonitorService.java", applyTokens(TPL_MONITOR_SERVICE_JAVA, cfg));
    writeTextFile(javaDir / "NotificationActionReceiver.java", applyTokens(TPL_RECEIVERS_JAVA, cfg));
    writeTextFile(javaDir / "BootReceiver.java", applyTokens(TPL_BOOT_RECEIVER_JAVA, cfg));
    writeTextFile(javaDir / "SettingsDialogHelper.java", applyTokens(TPL_SETTINGS_DIALOG_JAVA, cfg));
    writeTextFile(javaDir / "MainActivity.java", applyTokens(TPL_MAIN_ACTIVITY_JAVA, cfg));
    std::cout << "[OK] 10 file Java (WebView Cache, Notif, Getar, Service, Settings) dibuat.\n";

    // 4. Salin Ikon (ico.png) ke semua density mipmap + adaptive foreground + large icon
    fs::path icoSrc(cfg.iconPath);
    if (fs::exists(icoSrc) && fs::is_regular_file(icoSrc)) {
        const std::vector<std::string> densities = {
            "mipmap-mdpi", "mipmap-hdpi", "mipmap-xhdpi", "mipmap-xxhdpi", "mipmap-xxxhdpi"
        };
        for (const auto& d : densities) {
            copyBinaryFile(icoSrc, resDir / d / "ic_launcher.png");
            copyBinaryFile(icoSrc, resDir / d / "ic_launcher_round.png");
        }
        copyBinaryFile(icoSrc, resDir / "drawable-nodpi" / "ic_launcher_fg.png");
        copyBinaryFile(icoSrc, resDir / "drawable-nodpi" / "app_logo.png");
        std::cout << "[OK] Ikon dipasang dari " << icoSrc.string()
                  << " (" << inspectPngInfo(icoSrc) << ").\n";
    } else {
        // Fallback aman agar resource compiler tidak gagal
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

    // 7. Buat Workflow GitHub Actions 1-Step (.github/workflows/build-apk.yml)
    if (cfg.generateWorkflow) {
        writeTextFile(cfg.workflowPath, applyTokens(TPL_GITHUB_WORKFLOW, cfg));
        std::cout << "[OK] Workflow GitHub Actions dibuat di " << cfg.workflowPath << "\n";
    }

    std::cout << "==========================================================\n";
    std::cout << "  SELESAI! Proyek siap di-build menjadi APK di GitHub.\n";
    std::cout << "  Langkah push ke GitHub:\n";
    std::cout << "    1) Upload: cbt_pengawas_apk_generator.cpp, ico.png,\n";
    std::cout << "       splash.png, pengawas.html, dan .github/workflows/build-apk.yml\n";
    std::cout << "    2) Push ke branch main -> GitHub Actions otomatis build APK!\n";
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