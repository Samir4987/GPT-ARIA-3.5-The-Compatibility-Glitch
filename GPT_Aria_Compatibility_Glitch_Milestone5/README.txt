GPT x ARIA 3.5: THE COMPATIBILITY GLITCH
=======================================
MILESTONE 5: RULE 69 CONTROL IMPLEMENTATION

Target: Windows 10, 32-bit, C++17, native Win32/GDI+.

RULE 69
-------
The game accepts only these keyboard controls:
WEIASDFGHJKLZXCVBM

TITLE SCREEN
------------
G = New game
F = Load save
H = Open controls panel
M = Toggle music

EXPLORATION
-----------
W / A / S / D = Move
E = Interact with characters, portals and items
I = Open / close inventory
L = Open / close quest journal
H = Open / close controls panel
M = Toggle music

DIALOGUE
--------
J = Previous dialogue line
K = Continue to the next line

ARCHIVE CORE PUZZLE
-------------------
J = Safe restoration choice
K = Risky restoration choice
B = Return to the archive map

ENDING
------
G = Return to title screen

All other gameplay key inputs (including Enter, Space, Escape, arrow keys,
Q, 1 and 2) are ignored by the game. The operating system's window controls
are separate from in-game controls.

SPRITE ASSETS
-------------
The five imported character designs remain in assets/characters:
GPT, ARIA 3.5, Archive Keeper, Gallery Curator and Garden Guide.
Each character has idle, walk A, walk B and gesture PNG poses.
Keep the assets folder beside the executable.

BUILD
-----
1. Install 32-bit MinGW-w64 GCC (i686) and ensure g++ is on PATH.
2. Double-click build_32bit.bat.
3. Run GPT_Aria_Compatibility_Glitch.exe from this folder.
4. Keep assets/ beside the executable.

BUILD / TEST NOTE
-----------------
The source has been updated. This environment does not have an i686 Windows
cross-compiler, so the Windows EXE has not been compiled or runtime-tested.
Build on the target Windows PC with i686 MinGW and verify the controls.
