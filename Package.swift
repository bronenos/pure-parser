// swift-tools-version:5.1

import PackageDescription

let package = Package(
    name: "PureParserSwift",
    products: [
        .library(
            name: "PureParserCpp",
            targets: ["PureParser"]),
        .library(
            name: "PureParserC",
            targets: ["PureParser", "pure_parser"]),
        .library(
            name: "PureParserSwift",
            targets: ["PureParser", "pure_parser", "PureParserSwift"])
    ],
    dependencies: [
    ],
    targets: [
        .target(
            name: "PureParser",
            dependencies: [],
            path: "cpp_src",
            sources: [
                "PureScanner.cpp", "PureParser.cpp"
            ],
            publicHeadersPath: "."),
        .target(
            name: "pure_parser",
            dependencies: ["PureParserCpp"],
            path: "c_wrapper",
            sources: [
                "pure_parser.cpp"
            ],
            publicHeadersPath: "."),
        .target(
            name: "PureParserSwift",
            dependencies: ["PureParserC"],
            path: "swift_wrapper",
            sources: [
                "PureParser.swift"
            ])
    ],
    cxxLanguageStandard: .cxx1z
)
