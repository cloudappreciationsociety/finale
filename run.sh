#!/bin/bash

set -e

mkdir -p build

cmake -B build -G "Unix Makefiles" 
cmake --build build --target run -j 8