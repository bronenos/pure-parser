// swift-tools-version:5.1

import PackageDescription

let package = Package(
    name: "PureParser",
    products: [
        .library(
            name: "PureParser",
            targets: ["PureParser"]),
    ],
    dependencies: [
    ],
    targets: [
        .target(
            name: "PureParser",
            dependencies: []),
        .testTarget(
            name: "PureParserTests",
            dependencies: ["PureParser"]),
    ],
    cxxLanguageStandard: .cxx1z
)
