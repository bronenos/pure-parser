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
            path: "swift_wrapper"),
        .testTarget(
            name: "PureParserTests",
            dependencies: ["PureParser"],
            path: "swift_wrapper")
    ],
    cxxLanguageStandard: .cxx1z
)
