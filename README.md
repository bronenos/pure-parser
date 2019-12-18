## What is PureParser

[![CI Status](https://img.shields.io/travis/bronenos/PureParser.svg?style=flat)](https://travis-ci.org/bronenos/PureParser)
[![Version](https://img.shields.io/cocoapods/v/PureParser.svg?style=flat)](https://cocoapods.org/pods/PureParser)
[![License](https://img.shields.io/cocoapods/l/PureParser.svg?style=flat)](https://cocoapods.org/pods/PureParser)
[![Platform](https://img.shields.io/cocoapods/p/PureParser.svg?style=flat)](https://cocoapods.org/pods/PureParser)

PureParser is a tool that was designed to simplify the process of adopting the localizable strings if many conditions could cause those strings to look in different ways.

PureParser allows putting the basic logic into strings themselves to control the output, and still keep it human-readable.

## Install

### C++ static library

```
git clone https://github.com/JivoSite/pure-parser.git
cd pure-parser
make cpp_lib // check `build` folder
```

### C static library

```
git clone https://github.com/JivoSite/pure-parser.git
cd pure-parser
make c_lib // check `build` folder
```

### Swift Package Manager

```
https://github.com/JivoSite/pure-parser.git
```

### Cocoapods

```
pod 'PureParser'
```

## Usage

### C++ example

```
PureParser parser;
const std::string formula = "You have $[:none: no coupons ## :one: one coupon ## $number coupons] $[:expiring: expiring on $date]";

parser.enableAlias("one");
parser.enableAlias("expiring");
parser.assignVariable("date", "11/11/19");
parser.perform(formula, true, true);

// You have one coupon expiring on 11/11/19
```

### C example

```
pure_config_t config;
pure_parser_t parser;
const char *formula = "You have $[:none: no coupons ## :one: one coupon ## $number coupons] $[:expiring: expiring on $date]";

pure_config_set_default(&config)
pure_parser_init(&parser, &config)

pure_parser_enable_alias(&parser, "one")
pure_parser_enable_alias(&parser, "expiring")
pure_parser_assign_var(&parser, "date", "11/11/19")

char *result_buff = NULL;
size_t result_len = 0;
pure_parser_perform(&parser, formula, true, true, &result_buff, &result_len);

// You have one coupon expiring on 11/11/19
```

### Swift example

```
let parser = PureParser()
let formula = "You have $[:none: no coupons ## :one: one coupon ## $number coupons] $[:expiring: expiring on $date]";

parser.activate(alias: "one", true)
parser.activate(alias: "expiring", true)
parser.assign(variable: "date", value: "11/11/19")
parser.perform(formula, collapseSpaces: true, resetOnFinish: true)
```

## What's inside

There are five main terms: **frame**, **variable**, **block**, **alias**, and **formula**.  
Let's take a look a bit closer.

#### Frame

> Frame is a portion of text to be parsed that can contain any logical elements, if needed.

```
PureParser parser;
const char *formula = "Hello world";

parser.perform(formula, true, true);
// "Hello world"
```

#### Variable

> Variable is the named logical element that you could assigned to a textual value, or don't set at all.
>
> By default, variable starts with dollar sign like `$variableName`.

```
PureParser parser;
const char *formula = "You saved the photo into folder '$folder'.";

parser.assignVariable("folder", "Family");
parser.perform(formula, true, true);
// "You saved the photo into folder 'Family'."
```

#### Block

> Block is a logical element that contain one or more **frames** separated by special token. The purpose of **block** is to parse the sequence of its **frames** and get the first **frame** that was parsed successfully.
>
> If none of its frames can be successfully parsed, the block becomes illegal itself and will be skipped by his parent. Blocks can be nested.
>
> By default, block starts with dollar sign, and surrounds his frames between separators by square brackets like `$[first frame ## second frame ## third frame]`.

```
PureParser parser;
const char *formula = "You saved the photo into $[folder '$folder' ## default folder].";

parser.perform(formula, true, true);
// "You saved the photo into default folder."

parser.assignVariable("folder", "Family");
parser.perform(formula, true, true);
// "You saved the photo into folder 'Family'."
```

```
PureParser parser;
const char *formula = "You saved the photo $[into folder '$folder'].";

parser.perform(formula, true, true);
// "You saved the photo."

parser.assignVariable("folder", "Family");
parser.perform(formula, true, true);
// "You saved the photo into folder 'Family'."
```

#### Alias

> Alias is a virtual name for any frame. If you assign alias to the frame, it'll become inactive by default. It means, the parsing process will not use that frame as legal result when executing the block.
> 
> This can be useful if you need to select a frame within block, if your frames does not contain any **variable** to control the parsing flow.
>
> By default, **alias** is surrounded by colons and is placed as first element in the frame like `You have $[:no-money: no ## enough] money`. Aliases are not parsed into output.

```
PureParser parser;
const char *formula = "You have $[:none: no coupons ## :one: one coupon ## $number coupons]";

parser.perform(formula, true, true);
// "" // no alias activated, no variables set

parser.enableAlias("none");
parser.perform(formula, true, true);
// "You have no coupons"

parser.enableAlias("one");
parser.perform(formula, true, true);
// "You have one coupon"

parser.assignVariable("number", "12");
parser.perform(formula, true, true);
// "You have 12 coupons"
```

#### Formula

> Finally, **formula** is just a root frame that you pass into the parser.

## Author and License

JivoSite LLC, <info@jivosite.com>, 2019.

PureParser is available under the MIT license. See the LICENSE file for more info.
