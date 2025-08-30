# Space Adventure

A multiplayer peer-to-peer space adventure game similar to Elite, where players can explore space, report their locations to other peers, and engage in combat when they're close enough.

## Features

- Cross-platform multiplayer using peer-to-peer networking
- Space physics with realistic movement
- Combat system with projectiles
- Simple 2D graphics

## Dependencies

- C++17 compatible compiler
- CMake 3.10 or higher
- SFML 2.5 or higher

### Installing Dependencies

#### Windows

1. Install CMake: Download and install from [cmake.org](https://cmake.org/download/)
2. Install SFML:
   - Option 1: Download prebuilt libraries from [SFML website](https://www.sfml-dev.org/download.php)
   - Option 2: Use vcpkg: `vcpkg install sfml`

#### macOS

Using Homebrew:
```bash
brew install cmake
brew install sfml
```

#### Linux (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install cmake
sudo apt install libsfml-dev
```

## Building the Game

### Windows (Visual Studio)

1. Clone the repository
2. Open a command prompt in the project directory
3. Run:
```
mkdir build
cd build
cmake -G "Visual Studio 16 2019" -A x64 ..
```
4. Open the generated solution file in Visual Studio
5. Build the solution

### Windows (MinGW)

1. Clone the repository
2. Open a command prompt in the project directory
3. Run:
```
mkdir build
cd build
cmake -G "MinGW Makefiles" ..
mingw32-make
```

### macOS and Linux

1. Clone the repository
2. Open a terminal in the project directory
3. Run:
```
mkdir build
cd build
cmake ..
make
```

## Running the Game

### Command Line Options

```
./SpaceAdventure [options]
Options:
  --name <name>    Set player name (default: Player)
  --port <port>    Set network port (default: 12345)
  --help           Show this help message
```

### Examples

Start the game with default settings:
```
./SpaceAdventure
```

Start the game with a custom player name:
```
./SpaceAdventure --name Pilot
```

Start the game with a custom port:
```
./SpaceAdventure --port 12346
```

## Network Setup

For multiplayer to work across different computers:

1. Make sure all players are on the same local network, or configure port forwarding on your router to allow incoming connections on the port used by the game (default: 12345)
2. If using a firewall, allow the game to access the network

## Controls

- W or Up Arrow: Thrust forward
- S or Down Arrow: Thrust backward
- A or Left Arrow: Rotate left
- D or Right Arrow: Rotate right
- Space or Left Mouse Button: Fire

## Game Mechanics

- Players control spaceships in a 2D space environment
- When players are close to each other, they can engage in combat
- Use your weapons to reduce the health of enemy ships
- Avoid collisions with other ships

## Troubleshooting

### Common Issues

1. **Game doesn't start**: Make sure SFML libraries are properly installed and in your path
2. **Can't connect to other players**: Check your firewall settings and make sure all players are using the same port
3. **Missing assets**: The game will use fallback shapes if the asset files are not found

## License

This project is licensed under the MIT License - see the LICENSE file for details.