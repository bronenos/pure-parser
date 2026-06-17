plugins {
    kotlin("multiplatform")
    id("com.android.library")
}

import org.gradle.internal.os.OperatingSystem

val repoRoot = rootProject.projectDir
val hostJniOutputDir = layout.buildDirectory.dir("host-jni")
val hostJniLibraryName = when {
    OperatingSystem.current().isMacOsX -> "libpure_parser.dylib"
    OperatingSystem.current().isLinux -> "libpure_parser.so"
    else -> null
}

kotlin {
    applyDefaultHierarchyTemplate()

    androidTarget {
        compilations.all {
            compileTaskProvider.configure {
                compilerOptions {
                    jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17)
                }
            }
        }
    }

    iosArm64()
    iosSimulatorArm64()

    jvm()

    wasmJs {
        browser()
    }

    sourceSets {
        val commonTest by getting {
            dependencies {
                implementation(kotlin("test"))
            }
        }

        val androidUnitTest by getting {
            dependencies {
                implementation(kotlin("test"))
            }
        }
    }
}

android {
    namespace = "dev.bronenos.pureparser"
    compileSdk = 35

    defaultConfig {
        minSdk = 21

        externalNativeBuild {
            cmake {
                cppFlags += "-std=c++17"
                arguments += listOf("-DANDROID_STL=c++_shared")
            }
        }

        ndk {
            abiFilters += listOf("armeabi-v7a", "arm64-v8a", "x86", "x86_64")
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
}

if (hostJniLibraryName != null) {
    val buildHostJniForUnitTests = tasks.register<Exec>("buildHostJniForUnitTests") {
        val outputFile = hostJniOutputDir.get().asFile.resolve(hostJniLibraryName)
        inputs.files(
            file("$repoRoot/cpp_src/PureScanner.cpp"),
            file("$repoRoot/cpp_src/PureParser.cpp"),
            file("$repoRoot/c_wrapper/pure_parser.cpp"),
            file("src/androidMain/cpp/pure_parser_jni.cpp"),
        )
        outputs.file(outputFile)

        doFirst {
            hostJniOutputDir.get().asFile.mkdirs()
        }

        val javaHome = System.getenv("JAVA_HOME")?.let(::File)
            ?: File(System.getProperty("java.home"))
        val jniInclude = javaHome.resolve("include")
        val jniPlatformInclude = when {
            OperatingSystem.current().isMacOsX -> jniInclude.resolve("darwin")
            OperatingSystem.current().isLinux -> jniInclude.resolve("linux")
            else -> error("Unsupported host OS for JNI unit tests")
        }

        commandLine(
            "clang++",
            "-shared",
            "-std=c++17",
            "-fPIC",
            "-O2",
            "-I",
            repoRoot.resolve("cpp_src").absolutePath,
            "-I",
            repoRoot.resolve("c_wrapper").absolutePath,
            "-I",
            jniInclude.absolutePath,
            "-I",
            jniPlatformInclude.absolutePath,
            repoRoot.resolve("cpp_src/PureScanner.cpp").absolutePath,
            repoRoot.resolve("cpp_src/PureParser.cpp").absolutePath,
            repoRoot.resolve("c_wrapper/pure_parser.cpp").absolutePath,
            layout.projectDirectory.file("src/androidMain/cpp/pure_parser_jni.cpp").asFile.absolutePath,
            "-o",
            outputFile.absolutePath,
        )
    }

    afterEvaluate {
        tasks.named<Test>("testDebugUnitTest") {
            dependsOn(buildHostJniForUnitTests)
            systemProperty("java.library.path", hostJniOutputDir.get().asFile.absolutePath)
        }
    }
}
