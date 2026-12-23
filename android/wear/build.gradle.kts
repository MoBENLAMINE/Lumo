plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
}

// Lumo on a Wear OS watch. Same application id and key as the phone app: that is how
// the two find each other through the Wear OS Data Layer, with nothing to pair.
android {
    namespace = "io.github.mobenlamine.lumo.wear"
    compileSdk = 35

    defaultConfig {
        applicationId = "io.github.mobenlamine.lumo.companion"
        minSdk = 30 // Wear OS 3
        targetSdk = 34
        versionCode = if (System.getenv("CI") != null) (System.currentTimeMillis() / 60_000 - 29_455_200).toInt() else 1
        versionName = System.getenv("LUMO_VERSION_NAME")?.ifBlank { null } ?: "0.2.0-dev"
    }

    val releaseKeystore = System.getenv("LUMO_KEYSTORE")?.let(::file)?.takeIf { it.exists() }
    signingConfigs {
        if (releaseKeystore != null) create("release") {
            storeFile = releaseKeystore
            storeType = "pkcs12"
            storePassword = System.getenv("LUMO_KEYSTORE_PASSWORD")
            keyAlias = System.getenv("LUMO_KEY_ALIAS")?.ifBlank { null } ?: "lumo"
            keyPassword = System.getenv("LUMO_KEYSTORE_PASSWORD")
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            signingConfig = signingConfigs.findByName("release") ?: signingConfigs.getByName("debug")
        }
    }

    sourceSets["main"].java.srcDir("../common/src")

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
    buildFeatures {
        compose = true
    }
}

dependencies {
    val composeBom = platform("androidx.compose:compose-bom:2024.12.01")
    implementation(composeBom)
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.foundation:foundation")
    implementation("androidx.wear.compose:compose-material:1.4.0")
    implementation("androidx.wear.compose:compose-foundation:1.4.0")
    implementation("androidx.activity:activity-compose:1.9.3")
    implementation("androidx.core:core-ktx:1.15.0")
    implementation("com.google.android.gms:play-services-wearable:18.2.0")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-play-services:1.9.0")
    // The watch's own voice and keyboard input.
    implementation("androidx.wear:wear-input:1.1.0")
    implementation("androidx.lifecycle:lifecycle-runtime-compose:2.8.7")
    // The tile.
    implementation("androidx.wear.tiles:tiles:1.4.1")
    implementation("androidx.wear.protolayout:protolayout:1.2.1")
    implementation("androidx.concurrent:concurrent-futures:1.2.0")
    implementation("androidx.wear.watchface:watchface-complications-data-source-ktx:1.2.1")
}
