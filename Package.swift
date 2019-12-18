// swift-tools-version:5.1

import PackageDescription

let package = Package(
    name: "PureParser",
    products: [
        .library(
            name: "PureParser",
            targets: ["PureParser"])
    ],
    dependencies: [
    ],
    targets: [
        .target(
            name: "PureParser",
            dependencies: [],
            path: "swift_wrapper",
            sources: ["PureParser.swift"]),
        .testTarget(
            name: "PureParserTests",
            dependencies: ["PureParser"],
            path: "swift_wrapper",
            sources: ["PureParserExamples.swift"])
    ],
    cxxLanguageStandard: .cxx1z
)
