## What is PureParser

[![Platform](https://img.shields.io/cocoapods/p/PureParser.svg?style=flat)](https://cocoapods.org/pods/PureParser)
[![CI](https://github.com/bronenos/pure-parser/actions/workflows/ci.yml/badge.svg)](https://github.com/bronenos/pure-parser/actions/workflows/ci.yml)
[![Version](https://img.shields.io/cocoapods/v/PureParser.svg?style=flat)](https://cocoapods.org/pods/PureParser)
[![License](https://img.shields.io/cocoapods/l/PureParser.svg?style=flat)](https://cocoapods.org/pods/PureParser)

PureParser is a tool that was designed to simplify adopting localizable strings when many conditions can change how those strings should read.

PureParser allows putting the basic logic into strings themselves to control the output, and still keep it human-readable.

## Install

Git release tags use a `v` prefix (for example `v3.0.2`). Consumer version numbers stay semver without the prefix (`3.0.2`).

### C++ static library

```
git clone https://github.com/bronenos/pure-parser.git
cd pure-parser
make cpp_lib
```

After that, please check the `build` folder for `PureParser.a` and `PureParser.hpp` files

### C static library

```
git clone https://github.com/bronenos/pure-parser.git
cd pure-parser
make c_lib
```

After that, please check the `build` folder for `pure_parser.a` and `pure_parser.h` files

### Swift Package Manager

```swift
dependencies: [
    .package(url: "https://github.com/bronenos/pure-parser.git", from: "3.0.2")
]
```

Then add `PureParser` as a dependency of your Swift target. Resolves from git tag `v3.0.2` as semver `3.0.2`.

### CocoaPods

```
pod 'PureParser', '~> 3.0'
```

`~> 3.0` allows any 3.x release (`>= 3.0`, `< 4.0`). Pin a specific patch with `pod 'PureParser', '3.0.2'`. The podspec sources from git tag `v3.0.2`.

### Kotlin Multiplatform

```kotlin
implementation("dev.bronenos:pureparser:3.0.2")
```

KMP artifacts are distributed through GitHub Packages once the version is published, so consumers must add the GitHub Packages Maven repository before resolving this dependency. Before a release is published, use the `includeBuild` flow in [docs/integrations/kmp.md](docs/integrations/kmp.md). The same guide covers repository credentials, web preload, and `PureParserConfig.standard`.

## Usage

### C++ example

```cpp
PureParser parser;
const std::string formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons] &[:expiring: expiring on &date]";

parser.enableAlias("one");
parser.enableAlias("expiring");
parser.assignVariable("date", "11/11/19");
const std::string output = parser.execute(formula, true, true);
```

> You have one coupon expiring on 11/11/19

You can find more examples at `./cpp_src/PureParserExamples.cpp`  
and run them by `make cpp_run`

### C example

```c
pure_parser_config_t config;
pure_parser_t parser;
const char *formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons] &[:expiring: expiring on &date]";

pure_parser_config_set_default(&config);
pure_parser_init(&parser, &config);

pure_parser_enable_alias(&parser, "one");
pure_parser_enable_alias(&parser, "expiring");
pure_parser_assign_var(&parser, "date", "11/11/19");

char *result_buff = NULL;
unsigned long result_len = 0;
pure_parser_execute(&parser, formula, true, true, &result_buff, &result_len);

// use result_buff / result_len
pure_parser_free_output(result_buff);
pure_parser_destroy(&parser);
```

> You have one coupon expiring on 11/11/19

You can find more examples at `./c_wrapper/pure_parser_examples.c`  
and run them by `make c_run`

### Swift example

```swift
let parser = PureParser()
let formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons] &[:expiring: expiring on &date]";

parser.activate(alias: "one", true)
parser.activate(alias: "expiring", true)
parser.assign(variable: "date", value: "11/11/19")
let output = parser.execute(formula, collapseSpaces: true, resetOnFinish: true)
```

> You have one coupon expiring on 11/11/19

Custom configuration and manual reset:

```swift
let config = PureParserConfig(
    elementToken: "@",
    blockOpenerToken: "{",
    blockCloserToken: "}",
    separatorToken: "|",
    aliasToken: "~",
    escapeToken: "\\"
)
let parser = PureParser(config: config)
parser.assign(variable: "name", value: "Ada")
parser.reset()
```

`PureParserConfig.standard` uses the same defaults as the C API (`pure_parser_config_set_default`).

You can find more examples at `./swift_wrapper/PureParserExamples.swift`  
and run them by `make swift_run`

### Kotlin example

```kotlin
val parser = PureParser(PureParserConfig.standard)
val formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons] &[:expiring: expiring on &date]"

parser.activate(alias = "one", enabled = true)
parser.activate(alias = "expiring", enabled = true)
parser.assign(variable = "date", value = "11/11/19")
val output = parser.execute(formula, collapseSpaces = true, resetOnFinish = true)
```

> You have one coupon expiring on 11/11/19

`PureParserConfig.standard` uses `&` as the element token so Kotlin string literals avoid `$` interpolation. For web targets (`js`, `wasmJs`), call `PureParserWeb.preload()` before creating a parser. See [docs/integrations/kmp.md](docs/integrations/kmp.md).

## What's inside

There are five main terms: **frame**, **variable**, **block**, **alias**, and **formula**.  
Let's take a closer look.

#### Frame

> Frame is a portion of text to be parsed that can contain any logical elements, if needed.

```cpp
PureParser parser;
const char *formula = "Hello world";

parser.execute(formula, true, true);
// "Hello world"
```

#### Variable

> Variable is the named logical element that you can assign to a textual value, or leave unset.
>
> By default, variables start with an ampersand like `&variableName`.

```cpp
PureParser parser;
const char *formula = "You saved the photo into folder '&folder'.";

parser.assignVariable("folder", "Family");
parser.execute(formula, true, true);
// "You saved the photo into folder 'Family'."
```

#### Block

> Block is a logical element that contains one or more **frames** separated by special tokens. The purpose of **block** is to parse the sequence of its **frames** and get the first **frame** that was parsed successfully.
>
> If none of its frames can be successfully parsed, the block becomes illegal itself and will be skipped by its parent. Blocks can be nested.
>
> By default, blocks start with an ampersand and surround their frames between separators by square brackets like `&[first frame ## second frame ## third frame]`.

```cpp
PureParser parser;
const char *formula = "You saved the photo into &[folder '&folder' ## default folder].";

parser.execute(formula, true, true);
// "You saved the photo into default folder."

parser.assignVariable("folder", "Family");
parser.execute(formula, true, true);
// "You saved the photo into folder 'Family'."
```

```cpp
PureParser parser;
const char *formula = "You saved the photo &[into folder '&folder'].";

parser.execute(formula, true, true);
// "You saved the photo."

parser.assignVariable("folder", "Family");
parser.execute(formula, true, true);
// "You saved the photo into folder 'Family'."
```

#### Alias

> Alias is a virtual name for any frame. If you assign an alias to the frame, it'll become inactive by default. It means, the parsing process will not use that frame as a legal result when executing the block.
>
> This can be useful if you need to select a frame within a block if your frames do not contain any **variable** to control the parsing flow.
>
> By default, **alias** is surrounded by colons and is placed as first element in the frame like `You have &[:no-money: no ## enough] money`. Aliases are not parsed into output.

```cpp
PureParser parser;
const char *formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]";

parser.execute(formula, true, true);
// "You have" // block empty, prefix slice remains

parser.enableAlias("none");
parser.execute(formula, true, true);
// "You have no coupons"

parser.enableAlias("one");
parser.execute(formula, true, true);
// "You have one coupon"

parser.assignVariable("number", "12");
parser.execute(formula, true, true);
// "You have 12 coupons"
```

#### Formula

> Finally, **formula** is just a root frame that you pass into the parser.

## Production notes

### Migration to 3.0

All default configurations now use `&name` for variables and `&[...]` for blocks. In stored formulas, migrate DSL prefixes only, not literal currency, email addresses or other text. Review existing literal ampersands before variable names or `[`; enable escaping if needed. To keep 2.x formulas unchanged in Kotlin, pass `PureParserConfig.standard.copy(elementToken = "$")` (old standard) or `.copy(elementToken = "@")` (old Kotlin preset). Native callers can likewise set the element token explicitly.

### Migration to 2.0

v2.0.0 renames configuration symbols in C/C++:

- **C++:** replace `PureConfig` with `PureParserConfig`
- **C:** use the v2 default-config initializer `pure_parser_config_set_default()`
- **Swift:** existing `PureParser()` code works unchanged; new APIs are `PureParserConfig`, `init(config:)`, and `reset()`
- **Kotlin Multiplatform:** additive module `dev.bronenos.pureparser` — does not change Swift/C APIs. See [docs/integrations/kmp.md](docs/integrations/kmp.md).

### Thread safety

`PureParser` is **not thread-safe**. Use one parser instance per thread or provide external synchronization.

### C API memory ownership

`pure_parser_execute()` allocates `*output` on the heap when the result is non-empty. The caller must release it with `pure_parser_free_output()`. See [docs/api-c.md](docs/api-c.md).

### Extended execution API

C++, C, Swift, and Kotlin provide additive `executeEx` APIs that return structured status and optional `error_offset` without changing the behavior of `execute()`. Statuses distinguish success, resolve errors, and parse errors.

Swift:

```
let result = parser.executeEx("&name", collapseSpaces: true, resetOnFinish: true)
// result.status == .resolveError when variable is unset
```

Kotlin:

```
val result = parser.executeEx("&name", collapseSpaces = true, resetOnFinish = true)
// PureParserStatus.ResolveError when variable is unset
```

### Escaping (opt-in)

Escaping is disabled by default. Set `escape_token` in `PureParserConfig` / `pure_parser_config_t` (for example to `"\\"`) to treat DSL token sequences like `\\&`, `\\[`, `\\]`, `\\##`, and `\\:` as literal characters. Other backslash pairs are preserved. See [docs/grammar.md](docs/grammar.md).

### Tests

```bash
# Legacy C/C++/Swift tests
make test
make test_cpp
make test_c
swift test
make asan

# KMP local matrix
./gradlew :pureparser:testDebugUnitTest :pureparser:jvmTest \
  :pureparser:iosSimulatorArm64Test \
  :pureparser:jsBrowserTest :pureparser:wasmJsBrowserTest
```

iOS simulator tests require macOS and Xcode. The current GitHub Actions workflow runs the legacy C/C++/Swift jobs; run the KMP matrix locally or add KMP jobs to CI before relying on CI-only verification.

## Author and License

bronenos [stan@potemkin.me](mailto:stan@potemkin.me), 2019-2026.

PureParser is available under the MIT license.  
See the LICENSE file for more info.