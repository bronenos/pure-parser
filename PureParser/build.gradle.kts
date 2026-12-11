import com.vanniktech.maven.publish.JavadocJar
import com.vanniktech.maven.publish.KotlinMultiplatform
import org.gradle.internal.os.OperatingSystem
import org.jetbrains.kotlin.gradle.plugin.mpp.KotlinNativeTarget
import org.jetbrains.kotlin.konan.target.Family

plugins {
    kotlin("multiplatform")
    id("com.android.library")
    id("maven-publish")
    id("com.vanniktech.maven.publish.base") version "0.34.0"
}

group = "dev.bronenos"
version = providers.gradleProperty("releaseVersion").getOrElse("3.0.4")

val repoRoot = rootProject.projectDir
val nativeCppSources = listOf(
    repoRoot.resolve("cpp_src/PureScanner.cpp"),
    repoRoot.resolve("cpp_src/PureParser.cpp"),
    repoRoot.resolve("c_wrapper/pure_parser.cpp"),
)

val hostJniOutputDir = layout.buildDirectory.dir("host-jni")
val hostJniLibraryName = when {
    OperatingSystem.current().isMacOsX -> "libpureparser.dylib"
    OperatingSystem.current().isLinux -> "libpureparser.so"
    else -> null
}

kotlin {
    applyDefaultHierarchyTemplate {
        common {
            group("web") {
                withJs()
                withWasmJs()
            }
        }
    }

    androidTarget {
        publishLibraryVariants("release")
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

    js {
        browser {
            testTask {
                useKarma {
                    useChromeHeadless()
                    useConfigDirectory(project.projectDir.resolve("karma-js"))
                }
            }
        }
    }

    wasmJs {
        browser {
            testTask {
                useKarma {
                    useChromeHeadless()
                    useConfigDirectory(project.projectDir.resolve("karma-wasm"))
                }
            }
        }
    }

    sourceSets {
        val webMain by getting {
            dependencies {
                implementation("org.jetbrains.kotlinx:kotlinx-coroutines-core:1.10.1")
            }
        }

        val commonTest by getting {
            dependencies {
                implementation(kotlin("test"))
                implementation("org.jetbrains.kotlinx:kotlinx-coroutines-test:1.10.1")
            }
        }

        val androidUnitTest by getting {
            dependencies {
                implementation(kotlin("test"))
            }
        }

        val iosTest by getting {
            dependencies {
                implementation(kotlin("test"))
            }
        }

        val jvmTest by getting {
            dependencies {
                implementation(kotlin("test"))
            }
        }

        val jsTest by getting {
            dependencies {
                implementation(kotlin("test"))
                implementation("org.jetbrains.kotlinx:kotlinx-coroutines-core:1.10.1")
                implementation("org.jetbrains.kotlinx:kotlinx-coroutines-test:1.10.1")
            }
        }

        val wasmJsTest by getting {
            dependencies {
                implementation(kotlin("test"))
                implementation("org.jetbrains.kotlinx:kotlinx-coroutines-core:1.10.1")
                implementation("org.jetbrains.kotlinx:kotlinx-coroutines-test:1.10.1")
            }
        }
    }

    targets.withType<KotlinNativeTarget>().matching { it.konanTarget.family == Family.IOS }.configureEach {
        val targetName = name
        val sdk = when (targetName) {
            "iosArm64" -> "iphoneos"
            "iosSimulatorArm64" -> "iphonesimulator"
            else -> error("Unsupported iOS target: $targetName")
        }
        val minVersionFlag = when (sdk) {
            "iphoneos" -> "-miphoneos-version-min=12.0"
            "iphonesimulator" -> "-mios-simulator-version-min=12.0"
            else -> error("Unsupported iOS SDK: $sdk")
        }
        val nativeLibDir = layout.buildDirectory.dir("ios-native/$targetName")
        val nativeLibFile = nativeLibDir.map { it.file("libpureparser.a") }
        val nativeLibTaskName = "build${targetName.replaceFirstChar { char -> char.uppercase() }}NativeLib"

        val buildNativeLib = tasks.register<Exec>(nativeLibTaskName) {
            group = "build"
            inputs.files(nativeCppSources, repoRoot.resolve("c_wrapper/pure_parser.h"),
                fileTree(repoRoot.resolve("cpp_src")) { include("*.hpp") })
            outputs.file(nativeLibFile)

            doFirst {
                val outDir = nativeLibDir.get().asFile
                outDir.mkdirs()
                outDir.resolve("obj").mkdirs()
            }

            val outPath = nativeLibDir.get().asFile.absolutePath
            val objPath = "$outPath/obj"
            val includeCpp = repoRoot.resolve("cpp_src").absolutePath
            val includeC = repoRoot.resolve("c_wrapper").absolutePath
            val compileCommands = nativeCppSources.joinToString("\n") { source ->
                val objectName = source.nameWithoutExtension + ".o"
                """
                xcrun --sdk $sdk clang++ -arch arm64 -isysroot "$(xcrun --sdk $sdk --show-sdk-path)" $minVersionFlag -std=c++17 -O2 \
                  -I "$includeCpp" -I "$includeC" -c "${source.absolutePath}" -o "$objPath/$objectName"
                """.trimIndent()
            }

            commandLine(
                "bash",
                "-c",
                """
                set -euo pipefail
                $compileCommands
                xcrun ar rcs "$outPath/libpureparser.a" $objPath/*.o
                """.trimIndent(),
            )
        }

        compilations.getByName("main") {
            compileTaskProvider.configure {
                dependsOn(buildNativeLib)
            }

            cinterops {
                val pureParser by creating {
                    defFile(project.file("src/nativeInterop/cinterop/pure_parser.def"))
                    packageName("dev.bronenos.pureparser.cinterop")
                    includeDirs(repoRoot.resolve("c_wrapper"))
                    extraOpts("-libraryPath", nativeLibDir.get().asFile.absolutePath)
                    tasks.named(interopProcessingTaskName) {
                        inputs.file(nativeLibFile)
                        dependsOn(buildNativeLib)
                    }
                }
            }
        }

        compilations.configureEach {
            compileTaskProvider.configure {
                dependsOn(buildNativeLib)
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

val jvmNativesResourcesDir = layout.projectDirectory.dir("src/jvmMain/resources/natives")

tasks.register<Exec>("buildJvmNatives") {
    group = "build"
    description = "Build JVM JNI libraries and install them into jvmMain/resources/natives/"

    workingDir = repoRoot
    commandLine("bash", repoRoot.resolve("jvm/build_natives.sh").absolutePath)

    inputs.files(
        file("$repoRoot/cpp_src/PureScanner.cpp"),
        file("$repoRoot/cpp_src/PureParser.cpp"),
        file("$repoRoot/c_wrapper/pure_parser.cpp"),
        file("src/androidMain/cpp/pure_parser_jni.cpp"),
        file("$repoRoot/jvm/CMakeLists.txt"),
        file("$repoRoot/jvm/build_natives.sh"),
    )
    outputs.dir(jvmNativesResourcesDir)
}

tasks.named<Test>("jvmTest") {
    dependsOn(tasks.named("buildJvmNatives"))
}

tasks.named("jvmProcessResources") {
    dependsOn(tasks.named("buildJvmNatives"))
}

val webResourcesDir = layout.projectDirectory.dir("src/webMain/resources")
val wasmJsBrowserTestResourcesDir = layout.buildDirectory.dir("compileSync/wasmJs/test/testDevelopmentExecutable/kotlin")

fun emsdkAvailable(): Boolean {
    if (System.getenv("EMCC_SKIP") == "1") {
        return false
    }
    val emsdkRoot = System.getenv("EMSDK") ?: "${System.getProperty("user.home")}/.emsdk"
    val emccFromPath = providers.exec {
        commandLine("bash", "-lc", "command -v emcc")
        isIgnoreExitValue = true
    }.result.get().exitValue == 0
    return emccFromPath || file("$emsdkRoot/upstream/emscripten/emcc").exists()
}

tasks.register<Exec>("buildWasm") {
    group = "build"
    description = "Rebuild wasm artifacts with Emscripten (maintainer-only; skipped when emsdk is unavailable)"

    onlyIf { emsdkAvailable() }

    workingDir = repoRoot
    commandLine("bash", repoRoot.resolve("web/build_emscripten.sh").absolutePath)

    inputs.files(
        file("$repoRoot/cpp_src/PureScanner.cpp"),
        file("$repoRoot/cpp_src/PureParser.cpp"),
        file("$repoRoot/c_wrapper/pure_parser.cpp"),
        file("$repoRoot/web/build_emscripten.sh"),
    )
    outputs.files(
        webResourcesDir.file("pure_parser.js"),
        webResourcesDir.file("pure_parser.wasm"),
    )
}

// Use checked-in resources unless the maintainer explicitly requests a rebuild.
listOf("jsProcessResources", "wasmJsProcessResources").forEach { name ->
    tasks.named(name) { mustRunAfter("buildWasm") }
}

val syncWasmJsBrowserTestResources = tasks.register<Copy>("syncWasmJsBrowserTestResources") {
    dependsOn(
        tasks.named("wasmJsProcessResources"),
        tasks.named("wasmJsTestTestDevelopmentExecutableCompileSync"),
    )

    from(layout.buildDirectory.dir("processedResources/wasmJs/main")) {
        include("pure_parser*")
    }
    into(wasmJsBrowserTestResourcesDir)
}

tasks.named("wasmJsBrowserTest") {
    dependsOn(syncWasmJsBrowserTestResources)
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
        listOf("testDebugUnitTest", "testReleaseUnitTest").forEach { taskName ->
            tasks.named<Test>(taskName) {
                dependsOn(buildHostJniForUnitTests)
                systemProperty("java.library.path", hostJniOutputDir.get().asFile.absolutePath)
            }
        }
    }
}

mavenPublishing {
    configure(KotlinMultiplatform(javadocJar = JavadocJar.Empty(), androidVariantsToPublish = listOf("release")))

    val repository = "github.com/bronenos/pure-parser"
    pom {
        name.set("PureParser")
        description.set("A lightweight template parser for Kotlin Multiplatform, backed by a C++ core.")
        url.set("https://$repository")
        licenses {
            license {
                name.set("MIT License")
                url.set("https://opensource.org/licenses/MIT")
            }
        }
        developers {
            developer {
                id.set("bronenos")
                name.set("Stan Potemkin")
                url.set("https://github.com/bronenos")
            }
        }
        scm {
            url.set("https://$repository")
            connection.set("scm:git:https://$repository.git")
            developerConnection.set("scm:git:ssh://git@$repository.git")
        }
    }

    // Keep signing credentials optional for local builds and the existing GitHub Packages release.
    if (providers.gradleProperty("publishToCentral").isPresent) {
        publishToMavenCentral(automaticRelease = false)
        signAllPublications()
    }
}

publishing {
    repositories {
        maven {
            name = "GitHubPackages"
            url = uri("https://maven.pkg.github.com/bronenos/pure-parser")
            credentials {
                username = project.findProperty("gpr.user") as String?
                    ?: System.getenv("GITHUB_ACTOR")
                    ?: System.getenv("GPR_USER")
                password = project.findProperty("gpr.key") as String?
                    ?: System.getenv("GITHUB_TOKEN")
                    ?: System.getenv("GPR_KEY")
            }
        }
    }
}
