#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
box=vendor/cocos2d/external/Box2D
clang++ -arch x86_64 -std=c++14 -O2 -IClasses -I"$box/include" Classes/Battle.cpp Classes/Career.cpp tests/duels.cpp "$box/prebuilt/mac/libbox2d.a" -o build/duels
build/duels
