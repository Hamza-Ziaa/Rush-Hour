# Rush Hour - Programming Fundamentals (CS07)
Ali Raza (260201094) & Muhammad Hamza Zia (260201003) - Section A

Only `game.cpp` was written/changed. `util.cpp`, `util.h`, `CImg.h`, `Makefile` and `install-libraries.sh` are the original starter files.

**Controls:** menu `1` play, `2` leaderboard | taxi `R` red, `Y` yellow (faster), `A` random | type name + Enter |
arrow keys drive (hold to keep driving) | Space = pick up / drop off | Esc = quit.

---------------------------------------------------------------------------
## Ubuntu (VS Code or any terminal)
Open the project folder in VS Code (`code .`) or `cd` into it, then in the terminal:
```bash
sudo apt update
sudo apt install build-essential        # g++ compiler, first time only
bash install-libraries.sh               # game libraries, first time only
make                                    # compile
./game                                  # run
```
To rebuild from scratch: `make clean` then `make`.

---------------------------------------------------------------------------
## Windows without WSL (MSYS2)
I could not test this on Windows myself. The commands follow the standard MSYS2 setup, so if one fails send me the exact error message.

1. Download MSYS2 from https://www.msys2.org and install it. If C: is full, choose the folder `D:\msys64` in the installer.
2. From the Start menu open **"MSYS2 UCRT64"** (the yellow-ish icon; NOT "MSYS2 MSYS").
3. Install the compiler and libraries (once):
   ```bash
   pacman -Syu
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut mingw-w64-ucrt-x86_64-glew
   ```
   (`pacman -Syu` may close the window - just open "MSYS2 UCRT64" again and run the second command.)
4. Go to the project folder. Drive C: is `/c`, drive D: is `/d`; put the path in quotes if it has spaces:
   ```bash
   cd "/c/Users/Musa Laptop/Desktop/Projects/RushHour"
   ```
5. Compile and run:
   ```bash
   g++ -w -o game.exe util.cpp game.cpp -lfreeglut -lglew32 -lopengl32 -lglu32 -lgdi32
   ./game.exe
   ```
Run the game from the MSYS2 UCRT64 window (it knows where the DLL files are). Double-clicking `game.exe` may say a DLL is missing.

**Using VS Code with MSYS2:** open the project folder in VS Code, press Ctrl+Shift+P > "Terminal: Select Default Profile" and
add this to your VS Code `settings.json` so the built-in terminal is MSYS2, then open a new terminal and use steps 4-5:
```json
"terminal.integrated.profiles.windows": {
  "MSYS2 UCRT64": {
    "path": "D:\\msys64\\usr\\bin\\bash.exe",
    "args": ["--login", "-i"],
    "env": { "MSYSTEM": "UCRT64", "CHERE_INVOKING": "1" }
  }
},
"terminal.integrated.defaultProfile.windows": "MSYS2 UCRT64"
```
(change `D:\\msys64` if you installed MSYS2 somewhere else, for example `C:\\msys64`.)

---------------------------------------------------------------------------
## Before submitting
- Delete the compiled files: on Ubuntu `make clean`; on Windows delete `game.exe`. Also delete `highscores.txt` if it exists. Zip only source files.
- Sir's rule: only `game.cpp` may be changed. Ask him whether the file must be renamed to `rollno_project.cpp` (the Makefile only builds `game.cpp`).
- The project is individual: be ready to explain every part of the code in the demo.
