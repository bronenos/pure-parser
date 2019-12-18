// swift-tools-version:5.1

import PackageDescription

let package = Package(
    name: "PureParser",
    products: [
        .library(
            name: "PureParser",
            targets: ["PureParserSwift"])
    ],
    dependencies: [
    ],
    targets: [
        .target(
            name: "PureParser",
            dependencies: [],
            path: "cpp_src",
            publicHeadersPath: "cpp_src"),
        .target(
            name: "pure_parser",
            dependencies: [
                .target(name: "PureParser")
            ],
            path: "c_wrapper",
            publicHeadersPath: "c_wrapper"),
        .target(
            name: "PureParserSwift",
            dependencies: [
                .target(name: "pure_parser")
            ],
            path: "swift_wrapper")
    ],
    cxxLanguageStandard: .cxx1z
)
