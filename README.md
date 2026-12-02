# PixelWar Enhanced

A polished 2D arcade space shooter built with C++17, FreeGLUT/OpenGL and SQLite.
All game visuals are drawn procedurally in OpenGL, so no external sprite pack is required.

## Features
- Animated starfield, nebula glow, ship engine flames, energy rings and hit particles
- Smooth keyboard movement and continuous shooting
- Three difficulty settings
- Multiple enemy types, enemy projectiles, collisions, hull health and shield/repair pickups
- Progressive sectors and a multi-hit Overlord boss encounter
- Pause, restart after defeat, score saving and SQLite leaderboard
- Account registration and login using username/email and salted SHA-256 password hashes
- SQLite-backed player profiles with total games, cumulative score and highest score
- Logout and guest play without creating an account
- Player leaderboard ranked by each player's best score
- Graphics Lab with DDA-style line plotting, Bresenham point plotting and midpoint circle 8-way symmetry

## Windows build (Code::Blocks FreeGLUT already installed)

You need:
- MinGW-w64 g++ in PATH
- FreeGLUT headers and library
- SQLite3 development library (`sqlite3.h` and `libsqlite3.a` or `sqlite3.dll` import library)
- OpenGL/GLU system libraries (Windows normally provides `opengl32` and `glu32`)

### Option A: direct g++ command
Open CMD in this project folder and run this, adjusting the FreeGLUT and SQLite paths if your installation differs:

```bat
g++ -std=c++17 -O2 -Wall -I"C:\freeglut\include" -I"C:\sqlite\include" src\main.cpp -L"C:\freeglut\lib" -L"C:\sqlite\lib" -lfreeglut -lopengl32 -lglu32 -lsqlite3 -o PixelWar.exe
PixelWar.exe
```

If FreeGLUT is already installed in MinGW's standard include/lib folders, omit the `-I` and `-L` options:
```bat
g++ -std=c++17 -O2 src\main.cpp -lfreeglut -lopengl32 -lglu32 -lsqlite3 -o PixelWar.exe
PixelWar.exe
```

If `freeglut.dll` is missing at launch, copy it beside `PixelWar.exe` or add its `bin` folder to PATH.
If SQLite is not installed, install its development package for MinGW and adjust the include/library paths.

### Option B: CMake
```bat
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --config Release
.\build\pixelwar.exe
```
CMake must be able to locate FreeGLUT and SQLite3.

## Controls
- Arrow keys or WASD: move
- Space: shoot
- P: pause/resume
- Enter: start/restart
- L: leaderboard (menu)\n- R: register / I: login / P: profile / O: logout
- G: graphics lab (menu)
- 1 / 2 / 3: Easy / Normal / Hard (menu)
- Esc: return to menu

## Account system
From the main menu:
- `R`: Register a new account (username, email, password)
- `I`: Login with username or email and password
- `P`: Open the current player profile and statistics
- `O`: Logout and switch to guest mode
- `Enter`: Start a game (guest play is available without registration)

On the registration/login screen, use `Tab` to switch fields, type normally, use `Backspace` to edit, and press `Enter` to submit. Passwords are stored as salted SHA-256 hashes, never as plaintext. Passwords must be at least 6 characters. Usernames and email addresses must be unique.

## Database
`pixelwar.db` is created automatically beside the executable's current working directory. It contains `users` and `scores` tables. Scores are associated with the logged-in account; guest scores are stored without a user ID. Existing score databases are upgraded by adding the `user_id` column.

## Important notes
- This is a desktop game prototype/source project, not an installer.
- The project uses procedural OpenGL geometry instead of downloaded copyrighted sprites/audio.
- Registration, login, player profiles, guest play and logout are included in this build.
- The game has visual effects and animated gameplay, but no external music or sound files.
