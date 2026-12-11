# PureParser — Kotlin Multiplatform

Kotlin Multiplatform bindings for PureParser. The same C++ engine powers all targets; consumers do not build C++ themselves.

**Package:** `dev.bronenos.pureparser`  
**Maven coordinates:** `dev.bronenos:pureparser:3.0.2`

**Gradle module:** `:pureparser` (directory `PureParser/`)

> **Availability:** The `2.0.2` release was published on Linux and lacks the two iOS binaries. For all targets together, use [includeBuild](#install-via-includebuild) or publish this checkout with `./gradlew :pureparser:publishToMavenLocal` on macOS with Xcode and the Android SDK. For Maven Local, use `mavenLocal()` and version `3.0.2`. For tagged releases, use the tag version without `v`.

## Supported targets

| Target | Backend |
|--------|---------|
| `android` | JNI + CMake/NDK |
| `iosArm64`, `iosSimulatorArm64` | Kotlin/Native cinterop |
| `jvm` | JNI + prebuilt natives in JAR |
| `js`, `wasmJs` | Prebuilt Emscripten wasm in resources |

## Install via GitHub Packages

### 1. Repository

In the consumer `settings.gradle.kts`:

```kotlin
val gprUser = providers.gradleProperty("gpr.user")
    .orElse(providers.environmentVariable("GPR_USER"))
val gprKey = providers.gradleProperty("gpr.key")
    .orElse(providers.environmentVariable("GPR_KEY"))

dependencyResolutionManagement {
    repositories {
        google()
        mavenCentral()
        maven {
            url = uri("https://maven.pkg.github.com/bronenos/pure-parser")
            credentials {
                username = gprUser.orNull
                password = gprKey.orNull
            }
        }
    }
}
```

### 2. Credentials

Add to `~/.gradle/gradle.properties` (do not commit tokens):

```properties
gpr.user=YOUR_GITHUB_USERNAME
gpr.key=YOUR_GITHUB_PAT
```

Create a [Personal Access Token](https://github.com/settings/tokens) with scope **`read:packages`**.

Alternatively, set environment variables:

```bash
export GPR_USER=YOUR_GITHUB_USERNAME
export GPR_KEY=YOUR_GITHUB_PAT
```

| Property | Meaning |
|----------|---------|
| `gpr.user` | GitHub username |
| `gpr.key` | PAT for GitHub Packages authentication |

### 3. Dependency

In `shared/build.gradle.kts` (or equivalent):

```kotlin
kotlin {
    androidTarget()
    iosArm64()
    iosSimulatorArm64()
    jvm()
    js { browser() }
    wasmJs { browser() }

    sourceSets {
        commonMain.dependencies {
            implementation("dev.bronenos:pureparser:3.0.2")
        }
    }
}
```

## Install via includeBuild

For local development without Maven or before the GitHub Packages artifact is published, in the consumer `settings.gradle.kts`:

```kotlin
includeBuild("../pure-parser") {
    dependencySubstitution {
        substitute(module("dev.bronenos:pureparser"))
            .using(project(":pureparser"))
    }
}
```

Use the same `implementation("dev.bronenos:pureparser:3.0.2")` declaration in `commonMain`. The `includeBuild` block only changes where Gradle resolves the module from; the consumer API and coordinates stay the same.

## Usage

### Basic example

Both presets use `&`, which does not trigger Kotlin string interpolation:

```kotlin
import dev.bronenos.pureparser.PureParser
import dev.bronenos.pureparser.PureParserConfig

val parser = PureParser(PureParserConfig.standard)
val formula =
    "You have &[:none: no coupons ## :one: one coupon ## &number coupons] &[:expiring: expiring on &date]"

parser.activate(alias = "one", enabled = true)
parser.activate(alias = "expiring", enabled = true)
parser.assign(variable = "date", value = "11/11/19")

val output = parser.execute(formula, collapseSpaces = true, resetOnFinish = true)
// "You have one coupon expiring on 11/11/19"
```

### PureParserConfig

| Preset | `elementToken` | When to use |
|--------|----------------|-------------|
| `PureParserConfig.standard` | `&` | Same as C/Swift API defaults |

The standard preset uses block delimiters `[` and `]`, separator `##`, alias `:`, and no escape token. Migrate from the deprecated `PureParserConfig.kotlin` alias to `PureParserConfig.standard`; no template changes are required.

### executeEx

```kotlin
import dev.bronenos.pureparser.PureParserStatus

val result = parser.executeEx("&name", collapseSpaces = true, resetOnFinish = true)
when (result.status) {
    PureParserStatus.Success -> { /* result.output */ }
    PureParserStatus.ResolveError -> { /* result.errorOffset may be set */ }
    PureParserStatus.ParseError -> { /* result.errorOffset may be set */ }
    PureParserStatus.InvalidInput -> { }
}
```

### Web targets (`js`, `wasmJs`)

Call `PureParserWeb.preload()` before creating the first `PureParser` instance. Preload is a suspend function:

```kotlin
import dev.bronenos.pureparser.PureParserWeb
import kotlinx.coroutines.test.runTest // or your coroutine scope

runTest {
    PureParserWeb.preload()
    val parser = PureParser(PureParserConfig.standard)
    // ...
}
```

Consumers do **not** need Emscripten. Both web KLIBs include `pure_parser_bridge.js`, `pure_parser.js`, and `pure_parser.wasm`; the current Emscripten build embeds the parser wasm in `pure_parser.js` (`SINGLE_FILE=1`). A standalone `.wasm` request is therefore not the success criterion. Kotlin/JS requires the bridge as a module; Kotlin/Wasm loads `kotlin/pure_parser_bridge.js` relative to the page, then `pure_parser.js` alongside the bridge. If the app's production bundler does not deploy these resources, copy the two JS files from the Wasm KLIB into `kotlin/` under the deployed page. Verify on the served production build that `preload()` completes and the parser evaluates a known formula; library Karma tests alone do not check the app's asset paths.

#### Web parser lifetime (3.0.2+)

The same `PureParser` instance can execute multiple formulas. Neither `execute()` nor `executeEx()` destroys the parser. `reset()` and `resetOnFinish` clear variables and aliases, not the engine allocation. No `close()` call or application changes are required.

On both Web targets the library uses `FinalizationRegistry` to release the engine allocation after the parser becomes unreachable and its registered owner is garbage-collected. Leaving scope does not release the allocation immediately. Cleanup can be delayed indefinitely and is not guaranteed before a page or worker shuts down.

[Browser support](https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/FinalizationRegistry#browser_compatibility): Chrome/Edge 84+, Firefox 79+, Safari/iOS Safari 14.1+. These are API minimums, not Kotlin/Wasm minimums: Wasm also requires the Kotlin/Wasm engine features, including WasmGC. If the environment can run the target but does not expose `FinalizationRegistry`, parsing still works, **but there is no automatic per-parser cleanup**; engine allocations are retained until the engine runtime is discarded. Prefer a browser with `FinalizationRegistry` for long-running apps that create many parsers.

## Consumer smoke test

After adding the dependency, verify the shared module with a small common test:

```kotlin
import dev.bronenos.pureparser.PureParser
import dev.bronenos.pureparser.PureParserConfig
import kotlin.test.Test
import kotlin.test.assertEquals

class PureParserSmokeTest {
    @Test
    fun readmeCouponExample() {
        val parser = PureParser(PureParserConfig.standard)
        val formula =
            "You have &[:none: no coupons ## :one: one coupon ## &number coupons] &[:expiring: expiring on &date]"

        parser.activate(alias = "one", enabled = true)
        parser.activate(alias = "expiring", enabled = true)
        parser.assign(variable = "date", value = "11/11/19")

        assertEquals(
            "You have one coupon expiring on 11/11/19",
            parser.execute(formula, collapseSpaces = true, resetOnFinish = true),
        )
    }
}
```

For web tests, call `PureParserWeb.preload()` before creating `PureParser`.

## Consumer requirements

- Android consumers use the packaged Android native library; they do not compile the C++ core manually.
- JVM consumers load prebuilt natives from the JAR; they do not need to set `java.library.path`.
- Web consumers receive prebuilt `pure_parser.wasm` and JS glue from resources; they do not need Emscripten (emsdk).
- iOS consumers need the usual Kotlin/Native toolchain for their KMP project, but not a separate CocoaPods dependency on `PureParser`.

## Thread safety

`PureParser` is **not thread-safe**. Use one instance per thread or provide external synchronization.

## CocoaPods vs KMP

These are separate distribution paths:

| Path | Use for |
|------|---------|
| CocoaPods / SPM | Native Swift apps (`swift_wrapper/`) |
| KMP Maven / includeBuild | Shared Kotlin modules (`PureParser/`) |

Do not add the `PureParser` CocoaPod when consuming the KMP library from a shared Kotlin module.

## Troubleshooting

| Symptom | Likely cause | Fix |
|---------|--------------|-----|
| `401 Unauthorized` while resolving `dev.bronenos:pureparser` | Missing or invalid GitHub Packages credentials | Set `gpr.user` / `gpr.key` in `~/.gradle/gradle.properties` or `GPR_USER` / `GPR_KEY` environment variables. Ensure the PAT has `read:packages`. |
| `404 Not Found` from GitHub Packages | Package version is not published yet, or the token cannot access the package | Check [GitHub Packages](https://github.com/bronenos/pure-parser/packages), verify the version, and confirm token access to `bronenos/pure-parser`. |
| `IllegalStateException` on JS/Wasm when creating `PureParser` | Web runtime was not loaded | Call `PureParserWeb.preload()` before the first parser instance. |
| Old `$name` or `@name` is returned literally | The 3.0 default token is `&` | Migrate the formula to `&name`, or explicitly configure the legacy token. |

## Tests

From the repository root:

```bash
node --test tests/web-lifetime.test.cjs
./gradlew :pureparser:testDebugUnitTest :pureparser:jvmTest \
  :pureparser:iosSimulatorArm64Test \
  :pureparser:jsBrowserTest :pureparser:wasmJsBrowserTest
```

iOS simulator tests require macOS and Xcode.

## See also

- [Grammar](../grammar.md) — DSL tokens and resolution rules
- [C API](../api-c.md) — underlying native API
- [README](../../README.md) — C/C++/Swift install and examples
