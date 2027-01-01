plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
    // Screenshots of the screens, drawn on the JVM by Robolectric (./gradlew recordRoborazziDebug).
    id("io.github.takahirom.roborazzi")
}

android {
    namespace = "io.github.mobenlamine.nilo.companion"
    compileSdk = 35

    defaultConfig {
        applicationId = "io.github.mobenlamine.nilo.companion"
        minSdk = 28 // ChaCha20-Poly1305 in the platform
        // Google Play requires API 36 for new apps and updates since 31 August 2026.
        targetSdk = 36
        // On CI, minutes since 2026: every build installs over the one before. Locally, 1.
        versionCode = if (System.getenv("CI") != null) (System.currentTimeMillis() / 60_000 - 29_455_200).toInt() else 1
        versionName = System.getenv("NILO_VERSION_NAME")?.ifBlank { null } ?: "0.2.0-dev"
    }

    // The release key lives outside the repository: CI writes it from the
    // ANDROID_KEYSTORE_BASE64 / ANDROID_KEYSTORE_PASSWORD / ANDROID_KEY_ALIAS secrets and
    // passes its path here. Without it (a local build, a fork), the debug key signs the APK.
    val releaseKeystore = System.getenv("NILO_KEYSTORE")?.let(::file)?.takeIf { it.exists() }
    signingConfigs {
        if (releaseKeystore != null) create("release") {
            storeFile = releaseKeystore
            storeType = "pkcs12"
            storePassword = System.getenv("NILO_KEYSTORE_PASSWORD")
            keyAlias = System.getenv("NILO_KEY_ALIAS")?.ifBlank { null } ?: "lumo"
            keyPassword = System.getenv("NILO_KEYSTORE_PASSWORD")
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            isShrinkResources = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
            signingConfig = signingConfigs.findByName("release") ?: signingConfigs.getByName("debug")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
    sourceSets["main"].java.srcDir("../common/src")

    buildFeatures {
        compose = true
        buildConfig = true
    }
    testOptions {
        unitTests.isReturnDefaultValues = true
        unitTests.isIncludeAndroidResources = true
    }
}

dependencies {
    val composeBom = platform("androidx.compose:compose-bom:2024.12.01")
    implementation(composeBom)
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.foundation:foundation")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.compose.material:material-icons-core")
    implementation("androidx.core:core-ktx:1.15.0")
    implementation("androidx.activity:activity-compose:1.9.3")
    implementation("androidx.fragment:fragment-ktx:1.8.5")
    // Fingerprint, face or screen lock before a risky Allow.
    implementation("androidx.biometric:biometric:1.1.0")
    // The Wear OS Data Layer, to reach the Nilo app on a watch.
    implementation("com.google.android.gms:play-services-wearable:18.2.0")
    implementation("androidx.lifecycle:lifecycle-runtime-compose:2.8.7")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.9.0")
    // The QR scanner for pairing (ZXing, no Google services needed).
    implementation("com.journeyapps:zxing-android-embedded:4.3.0")

    testImplementation("junit:junit:4.13.2")
    testImplementation("org.json:json:20240303")
    testImplementation("org.robolectric:robolectric:4.14.1")
    testImplementation("io.github.takahirom.roborazzi:roborazzi:1.40.1")
    testImplementation("io.github.takahirom.roborazzi:roborazzi-compose:1.40.1")
    testImplementation("androidx.test.ext:junit:1.2.1")
    testImplementation("androidx.compose.ui:ui-test-junit4")
    debugImplementation("androidx.compose.ui:ui-test-manifest")
}

// CI runs the screenshots on their own (Robolectric downloads its Android runtime, which can be rate-limited):
// -PskipScreenshots leaves them out of the plain unit tests, so they never hold back the APK.
tasks.withType<Test>().configureEach {
    if (project.hasProperty("skipScreenshots")) exclude("**/ScreenshotTest*")
}
