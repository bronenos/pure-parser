# PureParser — Kotlin Multiplatform

Kotlin Multiplatform bindings for PureParser. The same C++ engine powers all targets; consumers do not build C++ themselves.

**Package:** `dev.bronenos.pureparser`  
**Maven coordinates:** `dev.bronenos:pureparser:2.0.0`  
**Gradle module:** `:pureparser` (directory `PureParser/`)

> **Availability:** Maven artifacts are published to [GitHub Packages](https://github.com/bronenos/pure-parser/packages) after release tag `2.0.0`. Until then, use [includeBuild](#install-via-includebuild) for local development.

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
dependencyResolutionManagement {
    repositories {
        google()
        mavenCentral()
        maven {
            url = uri("https://maven.pkg.github.com/bronenos/pure-parser")
            credentials {
                username = providers.gradleProperty("gpr.user").get()
                password = providers.gradleProperty("gpr.key").get()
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
            implementation("dev.bronenos:pureparser:2.0.0")
        }
    }
}
```

## Install via includeBuild

For local development without Maven, in the consumer `settings.gradle.kts`:

```kotlin
includeBuild("../pure-parser") {
    dependencySubstitution {
        substitute(module("dev.bronenos:pureparser"))
            .using(project(":pureparser"))
    }
}
```

Use the same `implementation("dev.bronenos:pureparser:2.0.0")` declaration in `commonMain`.

## Usage

### Basic example

Use `PureParserConfig.kotlin` so formulas can use `@` instead of `$` (avoids Kotlin string interpolation):

```kotlin
import dev.bronenos.pureparser.PureParser
import dev.bronenos.pureparser.PureParserConfig

val parser = PureParser(PureParserConfig.kotlin)
val formula =
    "You have @[:none: no coupons ## :one: one coupon ## @number coupons] @[:expiring: expiring on @date]"

parser.activate(alias = "one", enabled = true)
parser.activate(alias = "expiring", enabled = true)
parser.assign(variable = "date", value = "11/11/19")

val output = parser.execute(formula, collapseSpaces = true, resetOnFinish = true)
// "You have one coupon expiring on 11/11/19"
```

### PureParserConfig

| Preset | `elementToken` | When to use |
|--------|----------------|-------------|
| `PureParserConfig.standard` | `$` | Same as C/Swift API defaults |
| `PureParserConfig.kotlin` | `@` | Kotlin string literals (recommended for KMP) |

Both presets share block opener `[`, separator `##`, alias `:`, and optional `escapeToken`.

### executeEx

```kotlin
import dev.bronenos.pureparser.PureParserStatus

val result = parser.executeEx("@name", collapseSpaces = true, resetOnFinish = true)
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
    val parser = PureParser(PureParserConfig.kotlin)
    // ...
}
```

Prebuilt `pure_parser.wasm` and JS glue ship inside the library resources. Consumers do **not** need Emscripten (emsdk).

## Thread safety

`PureParser` is **not thread-safe**. Use one instance per thread or provide external synchronization.

## CocoaPods vs KMP

These are separate distribution paths:

| Path | Use for |
|------|---------|
| CocoaPods / SPM | Native Swift apps (`swift_wrapper/`) |
| KMP Maven / includeBuild | Shared Kotlin modules (`PureParser/`) |

Do not add the `PureParser` CocoaPod when consuming the KMP library from a shared Kotlin module.

## Tests

From the repository root:

```bash
./gradlew :pureparser:testDebugUnitTest :pureparser:jvmTest \
  :pureparser:iosSimulatorArm64Test \
  :pureparser:jsBrowserTest :pureparser:wasmJsBrowserTest
```

iOS simulator tests require macOS and Xcode.

## See also

- [Grammar](../grammar.md) — DSL tokens and resolution rules
- [C API](../api-c.md) — underlying native API
- [README](../../README.md) — C/C++/Swift install and examples
