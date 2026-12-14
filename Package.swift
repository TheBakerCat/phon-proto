// swift-tools-version: 5.9
// Copyright (c) 2026 Oleg Mishlanov
// SPDX-License-Identifier: BSD-3-Clause

import PackageDescription

let package = Package(
    name: "phon-proto",
    products: [
        .library(
            name: "PhonProto",
            targets: ["PhonProto"]
        ),
    ],
    targets: [
        .target(
            name: "PhonProto",
            path: ".",
            exclude: [
                "CMakeLists.txt",
                "Dockerfile",
                "LICENSE",
                "README.md",
                "cmake",
                "docs",
                "tests",
            ],
            sources: ["src"],
            publicHeadersPath: "include",
            cSettings: [
                .headerSearchPath("include"),
            ]
        ),
    ],
    cLanguageStandard: .c11
)
