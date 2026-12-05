import java.util.Properties
plugins { id("com.android.application"); id("org.jetbrains.kotlin.android") }
android {
    namespace = "app.clover.shell"
    compileSdk = 34
    defaultConfig { applicationId = "app.clover.shell"; minSdk = 26; targetSdk = 34; versionCode = 10; versionName = "1.6.2" }
    signingConfigs {
        create("release") {
            val f = rootProject.file("keystore.properties")
            if (f.exists()) {
                val props = Properties(); props.load(f.inputStream())
                storeFile = rootProject.file(props.getProperty("storeFile")); storePassword = props.getProperty("storePassword")
                keyAlias = props.getProperty("keyAlias"); keyPassword = props.getProperty("keyPassword") }
        }
    }
    buildTypes {
        release { isMinifyEnabled = false; signingConfig = signingConfigs.getByName("release") }
        debug { }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    kotlinOptions { jvmTarget = "17" }
}
dependencies {
    implementation("androidx.appcompat:appcompat:1.7.0")
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.webkit:webkit:1.11.0")
}
