#!/bin/bash

set -e

mkdir -p build

cmake -B build -G "MinGW Makefiles"
cmake --build build --target run