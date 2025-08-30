#!/bin/bash

# Simple build script for Space Adventure game

# Create build directory if it doesn't exist
mkdir -p build
cd build

# Run CMake with Makefile generator
cmake -G "Unix Makefiles" ..

# Build the project
make

# Check if build was successful
if [ $? -eq 0 ]; then
    echo "Build successful! Run the game with: ./SpaceAdventure"
else
    echo "Build failed. Please check the error messages above."
fi