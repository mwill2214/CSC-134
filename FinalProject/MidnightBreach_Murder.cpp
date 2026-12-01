// ============================================================================
// Midnight Breach - Choose Your Own Adventure (CSC 134)
// ============================================================================
// You are a security analyst. An intruder is stealing data from the company
// network. Collect the laptop, the admin token, and the firewall disk, then
// lock the intruder out from the Server Room before you run out of moves.
//
// This version combines Midnight Breach with the M6BONUS1 menu program.
// AI assistance: Claude (Anthropic).
//
// Concepts used: arrays (1D, parallel, 2D), loops (while/for), if/else,
// functions, enums, constants, strings, input validation, ASCII graphics,
// an adjacency list (exits[room][direction]), and numbered menus.
// Regular arrays only (no vectors).
//
// MENUS: every menu has at least 10 numbered options.
//   - Option 0 is ALWAYS "EXIT", so you can quit from any menu.
//   - Item menus list every item (18 now) plus BACK and EXIT.
//   - The suspect menu lists 8 suspects plus BACK and EXIT (10 options).
//   - Menus are printed HORIZONTALLY (several options per row).
//
// GRAPHICS: colors, a screen clear, and a "data stolen" progress bar, all
// done with ANSI escape codes (no extra libraries needed).
//
// ----------------------------------------------------------------------------
// WHAT WAS ADDED IN THIS VERSION (nothing that already existed was removed):
//   1. MORE COMMENTS      - every section, array, and function is explained.
//   2. DETAILED MAP       - showDetailedMap() draws a boxed floor plan with
//                           doors, locks, item counts, and a goal checklist.
//   3. MYSTERY HOUSE ART  - MYSTERY_HOUSE_ART (a mansion drawn in white line
//                           art) and showDoorView() (a doors-and-walls floor
//                           plan). Mystery House (1980, On-Line Systems) was
//                           the first adventure game with pictures: simple
//                           white line drawings on a black screen.
//   4. INSTRUCTIONS       - showInstructions() explains every menu button.
//                           It shows at start-up and under the Help option.
//
// WHAT WAS ADDED IN VERSION 3 (the murder mystery update):
//   5. MAP CLEAN-UP       - the old simple showMap() was REMOVED, as requested.
//                           The detailed map (showDetailedMap) is the only map.
//   6. 4 NEW ROOMS        - Data Center, CISO Office (crime scene), Loading Dock,
//                           and a locked Evidence Locker. The building is now a
//                           4 x 4 grid of 16 rooms.
//   7. 4 NEW ITEMS        - ciso keycard, encrypted drive, evidence bag, cctv tape
//                           (18 items total).
//   8. MURDER MYSTERY     - CISO Dr. Victor Hale was killed during the breach.
//                           8 suspects, 10 clues, and 4 new main-menu buttons:
//                           13 Talk, 14 Notes, 15 Search, 16 Accuse.
//   9. DATA BREACH BRANCH - decrypt the stolen-data drive in the Data Center for
//                           points and extra moves; save the server logs with the
//                           USB drive to learn which account stole the data.
//  10. STORY EVENTS       - warnings and strange events fire as time runs out.
//  11. MORE GRAPHICS      - new room art, item art, and a CASE SOLVED picture.
//  12. START_MOVES        - raised from 40 to 60 because the building is bigger.
//  13. HINTS              - corner hints were reworded (the building grew), and a
//                           second "case hint" line was added.
//
// ----------------------------------------------------------------------------
// TABLE OF CONTENTS (top to bottom of this file):
//   A. #include lines and Windows color support
//   B. ANSI color constants
//   C. Constants and enums (rooms, items, directions, menu numbers)
//   D. ASCII art arrays (rooms, title, win, lose, items, mansion, case solved)
//   E. Functions (enableColors ... showInstructions, then the mystery functions)
//   F. main(): data arrays, map building, game state, game loop, ending
// ============================================================================

// ---------- A. Libraries ----------
#include <iostream>    // cout / cin: printing text and reading the keyboard
#include <string>      // string type, to_string()
#include <limits>      // numeric_limits, used to clear bad input
#include <iomanip>     // setw, used to line up the horizontal menus
#include <cctype>      // toupper, used to make banner text ALL CAPS

/*
   windows.h comes with every Windows C++ compiler, so it is not an extra
   library. We only need it to switch on color support in the Windows
   console (see enableColors below). The #ifdef means Mac/Linux skip it.

   NOMINMAX stops windows.h from defining its own min and max, which would
   break numeric_limits<streamsize>::max() in getChoice().
*/
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

// "using namespace std" lets us write cout instead of std::cout everywhere.
using namespace std;

/*
   ---------- B. ANSI color codes ----------
   An ANSI escape code is a special string that starts with "\033[" .
   The terminal does not print it; instead it changes how the text after
   it looks. RESET turns everything back to normal, so always print RESET
   after colored text or the color will "leak" onto later lines.
*/
const string RESET   = "\033[0m";    // back to normal text
const string BOLD    = "\033[1m";    // thick/bright letters
const string DIM     = "\033[2m";    // faded letters
const string RED     = "\033[91m";   // danger, locked doors, blocked moves
const string GREEN   = "\033[92m";   // success, open exits
const string YELLOW  = "\033[93m";   // items, warnings, the player marker
const string BLUE    = "\033[94m";
const string MAGENTA = "\033[95m";   // hints
const string CYAN    = "\033[96m";   // menus and titles
const string WHITE   = "\033[97m";   // Mystery House line art is white
const string GRAY    = "\033[90m";   // dark / empty things
/*
   REVERSE swaps the text color and the background color. Printed after a
   color like GREEN, the text becomes a solid GREEN bar with dark letters,
   which makes a message look like a highlighted label. showBanner() uses it.
*/
const string REVERSE = "\033[7m";
const string CLEAR_SCREEN = "\033[2J\033[H";   // wipe screen, cursor to top

// ---------- C. Constants and enums ----------
/*
   An enum gives names to numbers. NORTH is 0, EAST is 1, SOUTH is 2,
   WEST is 3, and NUM_DIRECTIONS is 4 (the count). The last name in each
   enum is a trick: because the list starts at 0, the last value equals how
   many real entries came before it, so we can use it as an array size.
*/
enum Direction { NORTH, EAST, SOUTH, WEST, NUM_DIRECTIONS };

// Each room gets a number (0..11). Every room array is indexed by these.
enum Room { SECURITY_OFFICE, SERVER_ROOM, NETWORK_CLOSET, BREAK_ROOM,
            ARCHIVE, EXEC_OFFICE, LOBBY, GARAGE, ROOF, VAULT,
            CONF_ROOM, HELP_DESK,
            DATA_CENTER, CISO_OFFICE, LOADING_DOCK, EVIDENCE_LOCKER,   // NEW rooms
            NUM_ROOMS };                                          // 16 rooms

// Each item gets a number (0..13). Every item array is indexed by these.
enum Item { BADGE, LAPTOP, TOKEN, FIREWALL_DISK, VAULT_KEY, PRINTOUT,
            USB_DRIVE, FLASHLIGHT, HEADSET, COFFEE, ENERGY_DRINK,
            SKATEBOARD, MAP, STICKY_NOTE,
            CISO_KEYCARD, ENCRYPTED_DRIVE, EVIDENCE_BAG, CCTV_TAPE,   // NEW items
            NUM_ITEMS };                                          // 18 items

/*
   NEW - MURDER MYSTERY ENUMS
   Clue    : every piece of evidence you can find (10 clues).
             The first 7 point at the killer ("incriminating"); the last 3
             are alibis and statements.
   Suspect : the 8 people in the building. Marcus (0) is the killer, but the
             game never says so until you accuse him or the game ends.
   Like Room and Item, the last name in each enum is the COUNT.
*/
enum Clue { CLUE_FRAGMENT, CLUE_MUG, CLUE_DOOR_LOG, CLUE_SERVER_LOG,
            CLUE_RECEIPT, CLUE_CCTV, CLUE_GUARD,          // incriminating (0..6)
            CLUE_CFO, CLUE_HELPDESK, CLUE_ALIBI,          // alibis / statements
            NUM_CLUES };                                  // 10 clues
enum Suspect { MARCUS, DIANE, PRIYA, GORDON, ELENA, TOMAS, WEI, SAM,
               NUM_SUSPECTS };                            // 8 suspects

const int NO_CLUE = -1;             // "this suspect or room gives no clue"
const int NUM_INCRIMINATING = 7;    // clues 0..6 count as evidence against the killer
const int CLUES_NEEDED = 4;         // you need 4 incriminating clues before you may accuse
const int KILLER = MARCUS;          // the right answer

const int GRID_ROWS = 4;       // the building is 4 rows tall (was 3 before the mystery update)...
const int GRID_COLS = 4;       // ...and 4 columns wide (16 rooms)
const int IN_INVENTORY = -2;   // item is being carried
const int GONE = -3;           // item was used up
const int NO_EXIT = -1;        // no door in that direction
const int START_MOVES = 60;    // moves before the breach completes (was 40; the building is bigger now)

// Main menu option numbers (so the code reads like words, not numbers)
const int MENU_EXIT = 0;
const int MENU_NORTH = 1;
const int MENU_EAST = 2;
const int MENU_SOUTH = 3;
const int MENU_WEST = 4;
const int MENU_LOOK = 5;
const int MENU_TAKE = 6;
const int MENU_USE = 7;
const int MENU_INVENTORY = 8;
const int MENU_EXAMINE = 9;
const int MENU_MAP = 10;
const int MENU_HELP = 11;
const int MENU_HINT = 12;
// NEW main-menu buttons for the murder mystery
const int MENU_TALK = 13;       // talk to a suspect in the room
const int MENU_NOTES = 14;      // open your case notebook (clues and suspects)
const int MENU_SEARCH = 15;     // search the room for hidden clues (costs 1 move)
const int MENU_ACCUSE = 16;     // accuse the killer
const int MAIN_MENU_MAX = 16;   // the highest main-menu number

// Item sub-menu: options 1..18 pick an item, 19 goes back, 0 exits
const int ITEM_MENU_BACK = NUM_ITEMS + 1;   // = 19

// Suspect sub-menu: options 1..8 pick a suspect, 9 goes back, 0 exits
const int SUSPECT_MENU_BACK = NUM_SUSPECTS + 1;   // = 9

// Values returned by pickItem() when the player does not choose an item
const int PICK_BACK = -1;
const int PICK_EXIT = -2;

// Direction names for printing exits. DIR_NAMES[NORTH] is "north", etc.
const string DIR_NAMES[NUM_DIRECTIONS] = {"north", "east", "south", "west"};

/*
   NEW: short room names for the detailed map. A room box on the map is
   only 13 characters wide, so "Executive Office" would not fit. This is
   another parallel array: MAP_SHORT[room] goes with roomName[room].
*/
const string MAP_SHORT[NUM_ROOMS] = {
    "Security Off.",   // SECURITY_OFFICE
    "Server Room",     // SERVER_ROOM
    "Net Closet",      // NETWORK_CLOSET
    "Break Room",      // BREAK_ROOM
    "Archive",         // ARCHIVE
    "Exec Office",     // EXEC_OFFICE
    "Lobby",           // LOBBY
    "Garage",          // GARAGE
    "Roof",            // ROOF
    "Vault",           // VAULT
    "Conf Room",       // CONF_ROOM
    "Help Desk",       // HELP_DESK
    "Data Center",     // DATA_CENTER
    "CISO Office",     // CISO_OFFICE
    "Loading Dock",    // LOADING_DOCK
    "Evid. Locker"     // EVIDENCE_LOCKER
};

// ---------- D. ASCII pictures (one per room, same order as the Room enum) ----------
// Each picture is a "raw string" R"ART( ... )ART" so backslashes and quotes
// print exactly as drawn, with no escape characters needed.
// ROOM_ART[SERVER_ROOM] is the picture for the Server Room, and so on.
const string ROOM_ART[NUM_ROOMS] = {
// SECURITY_OFFICE
R"ART(   .-----------.  .-----------.  .-----------.
   | ! ALERT ! |  | > login:  |  | CAM 03    |
   | ######### |  | > root ?? |  |   [ o ]   |
   | UNAUTH'D  |  | > DENIED_ |  |    /|\    |
   '-----.-----'  '-----.-----'  '-----.-----'
   ______|______________|______________|______
  |   [::::::::::]    c[_]    (_)   [phone]  |
  |__________________________________________|
     ||                                  ||)ART",

// SERVER_ROOM
R"ART(   _________   _________   _________
  | ::::::: | | ::::::: | | ::::::: |
  | o o o o | | o o o o | | o * o * |==.
  | ------- | | ------- | | ------- |  |
  | o o o o | | o o o o | | * o * o |  |
  | ::::::: | | ::::::: | | ::::::: |  |
  |_________| |_________| |_________|  |
                                       '==> 1011 >> 0110 >> ???
                    >>> D A T A   L E A K >>>)ART",

// NETWORK_CLOSET
R"ART(   ________________________________     _________
  |[]|[]|[]|[]|[]|[]|[]|[]|[]|[]|[]|   |  _____  |
  |================================|   | |     | |
  | o  o  o  o  o  o  o  o  o  o  o|   | |  O--| |
  |  \  \  |  /  /  \  \  |  /  /  |   | |_____| |
  |   ~~~~~~~~ CABLES ~~~~~~~~~    |   |_________|
  |________________________________|     (safe is
          S W I T C H E S                  open!))ART",

// BREAK_ROOM
R"ART(   .-----------.              (   )   (  )
   |  S O D A  |               ) (     ) (
   |  [=] [=]  |           .---------------.
   |  [=] [=]  |           |  c[_]   c[_]  |
   |  [=] [=]  |           '---------------'
   |   _____   |              ||       ||
   |  |_____|  |              ||       ||
   '-----------'          ~ hummmmmmmm ~)ART",

// ARCHIVE
R"ART(   _________________________________
  | [BOX] [BOX]  [BOX] [BOX]  [BOX] |
  |=================================|
  | [||||] [||||]   [1998]  [2003]  |
  |=================================|
  | [BOX]   [old CRT]   [BOX] [BOX] |
  |_________________________________|
     .   dust   .     .    dust  .)ART",

// EXEC_OFFICE
R"ART(      ______________________________
     |  __________________________  |
     | |   CEO-PC   [LOGGED IN]   | |
     | |   user: ceo   pw: ****   | |
     | |__________________________| |
     |______________[__]____________|
      ______________||______________
     |______________________________|
            .-------.
            | CHAIR |   (still warm...)
            '-------')ART",

// LOBBY
R"ART(   _________________________________________
  |   ~~  W E L C O M E  ~~       .-----.   |
  |                               |12:00|   |
  |    ______________________     '-----'   |
  |   |   F R O N T  D E S K |    _____     |
  |   |______________________|   | | | |    |
  |______________________________|_|_|_|____|
              (nobody here)        doors)ART",

// GARAGE
R"ART(  .   .   .   .   .   .   .   .   .   .   .
      ________            ________
    _/   ||   \__       _/   ||   \__
   |  _        _ |     |  _        _ |    [P2]
   '-(_)------(_)'     '-(_)------(_)'
  .   .   .   .   .   .   .   .   .   .   .
       * flicker *            * flicker *)ART",

// ROOF
R"ART(            \ | /                    .--.
         --  ( O )  --              (    )  <- dish
            / | \                    '--'\
       |      |      |                    \
      -+-     |     -+-                    |
   ____|______|______|_____________________|___
  |       R  O  O  F        ~ ~ windy ~ ~      |)ART",

// VAULT
R"ART(   _______________________________
  |  ___________________________  |
  | |        .---------.        | |
  | |       /  .-'-'-.  \   [1] | |
  | |      |  (  -+-  )  |  [2] | |
  | |       \  '-.-.-'  /   [3] | |
  | |        '---------'        | |
  | |___________________________| |
  |_______________________________|
            V   A   U   L   T)ART",

// CONF_ROOM
R"ART(     o    o    o    o    o    o
   __|____|____|____|____|____|__      .------.
  |                              |     | /\_  |
  |   ( coffee rings )   c[_]    |     |/   \_|
  |______________________________|     '------'
     |    |    |    |    |    |           ||
     o    o    o    o    o    o     (chairs pushed back))ART",

// HELP_DESK
R"ART(   ______________________________________
  |  H E L P   D E S K   [ TICKETS: 47 ] |
  |______________________________________|
       _n_          _n_          _n_
      (o o)        (   )        (o o)
   ___[___]________[___]________[___]___
  |    #4521        #4522        #4523  |
  |_____________________________________|)ART",

// DATA_CENTER  (NEW)
R"ART(   ________________________________________
  | [::] [::] [::] [::] | [::] [::] [::]  |
  | [::] [::] [::] [::] | [::] [::] [::]  |
  |  ||    ||    ||    ||  ||    ||    || |
  |  cold air ~~ ~~ ~~  |  BACKUP  ARRAY  |
  |_____________________|_________________|
     [ 63 F ]      [ DISK 98% FULL ]   ><)ART",

// CISO_OFFICE  (NEW) - the crime scene
R"ART(   ____________________________________________
  |  [ CISO ]   ___________        .-.         |
  |  Dr. V. HALE|   desk    |     ( x )  chalk  |
  |             |___________|    --|-|--  line  |
  |   c[_ (mug, tipped)  ~~~       | |         |
  |_______________________________/   \_________|
  //// POLICE LINE - DO NOT CROSS ////)ART",

// LOADING_DOCK  (NEW)
R"ART(   _______________________________________
  |  ______   ______   ______   _______   |
  | | ==== | | ==== | | ==== | |  DOOR | |
  | | roll | | roll | | roll | |  4    | |
  | |______| |______| |______| |_______| |
  |_____|______|_____|______|_____|_______|
     [crates]    [pallet]     [ramp ///])ART",

// EVIDENCE_LOCKER  (NEW)
R"ART(   _________________________________
  | [#1] [#2] [#3] [#4] [#5] [#6]  |
  | [#7] [#8] [#9] [#10][#11][#12] |
  |================================|
  |  [BAG] [BAG]    .-----------.  |
  |  [BAG] [BAG]    | EVIDENCE  |  |
  |_________________|___________|__|
        CHAIN OF CUSTODY LOG)ART"
};

// The big title shown when the game starts.
const string TITLE_ART = R"ART(
 ===================================================
     __  ___________  _   ______________  ________
    /  |/  /  _/ __ \/ | / /  _/ ____/ / / /_  __/
   / /|_/ // // / / /  |/ // // / __/ /_/ / / /
  / /  / // // /_/ / /|  // // /_/ / __  / / /
 /_/  /_/___/_____/_/ |_/___/\____/_/ /_/ /_/
            ____  ____  _________   ________  __
           / __ )/ __ \/ ____/   | / ____/ / / /
          / __  / /_/ / __/ / /| |/ /   / /_/ /
         / /_/ / _, _/ /___/ ___ / /___/ __  /
        /_____/_/ |_/_____/_/  |_\____/_/ /_/
 ===================================================
   01001101 01001001 01000100  >> 12:00 AM >> )ART";

// Shown when the player wins (green).
const string WIN_ART = R"ART(
          _____________
         |  _________  |
         | |       / | |      ==============================
         | |      /  | |        S Y S T E M    S E C U R E
         | | \   /   | |        Intruder locked out!
         | |  \_/    | |      ==============================
          \ \_______/ /
           \_________/             \o/
                                    |    Great work, analyst!
                                   / \)ART";

// Shown when the moves run out (red).
const string LOSE_ART = R"ART(
            _________
          .'         '.
         /   _     _   \
        |   (x)   (x)   |
        |       ^       |
         \    '---'    /
          '.__|||||__.'
            |_______|
   10110 >> 01101 >> 11010 >>   [##########] 100%
      ===================================
         D A T A   S T O L E N
         The breach is complete.
      ===================================)ART";

// NEW - shown when you accuse the right suspect (handcuffs and a stamp).
const string SOLVED_ART = R"ART(
    ====================================================
       ___                              ___
      /   \____________=_______________/   \
      \___/                            \___/    (handcuffs)
    ====================================================
       C A S E   S O L V E D  -  T H E   K I L L E R
       I S   I N   C U S T O D Y
    ====================================================)ART";

/*
   NEW - MYSTERY HOUSE STYLE ART
   The 1980 game "Mystery House" drew every picture with thin white lines on
   a black screen: a big Victorian mansion, windows with lights in them,
   a moon, and bare trees. This picture copies that look. Only plain
   characters are used (/ \ | _ - . ' [ ] #) so it prints on any console.
   It is drawn in WHITE with showMansion() in the title screen.
*/
const string MYSTERY_HOUSE_ART = R"ART(
        *                          .              *
              .          _                 .
                        (_)       *                     .
     *            .                  |                     *
                              |      |  |
       /\                    /|\_____|_/|\          /\
      /  \       ___________/ |  _  _  | \________/  \
     /    \     /   _   _   \ | [_][_] | /  _   _   \ \
    /______\   |   [_] [_]   |_|_______|_|  [_] [_]   |__\
      ||  ||   |_____________|  _   _   _  |__________| ||
      ||  ||   |  [_]  [_]  | [_] [_] [_] | [_]   [_]  | ||
  ____||__||___|_____________|_____________|_____________|_||____
 |  _   _   _  |   _____    |  .-------.  |    _____    |  _  |
 | | | | | | | |  |  |  |   | |  DOOR  | |   |  |  |   | | | |
 |_|_|_|_|_|_|_|__|__|__|___|_|_______|_|___|__|__|___|_|_|_|_|
 ~~~~~~~~~  fence  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~  fence  ~~~~~~
        M I D N I G H T   B R E A C H   -   T H E   H O U S E)ART";

/*
   A color for each room's picture. This is another parallel array:
   ROOM_COLOR[i] goes with ROOM_ART[i], in the same order as the Room enum.
   The Garage is GRAY because it is dark in there.
*/
const string ROOM_COLOR[NUM_ROOMS] = {
    RED,      // Security Office - alarms
    CYAN,     // Server Room
    GREEN,    // Network Closet
    YELLOW,   // Break Room
    WHITE,    // Archive
    MAGENTA,  // Executive Office
    BLUE,     // Lobby
    GRAY,     // Parking Garage - dark
    CYAN,     // Roof
    YELLOW,   // Vault - gold
    BLUE,     // Conference Room
    GREEN,    // Help Desk
    CYAN,     // Data Center
    RED,      // CISO Office - crime scene
    YELLOW,   // Loading Dock
    MAGENTA   // Evidence Locker
};

// One-line icon for each item (same order as the Item enum)
const string ITEM_ICON[NUM_ITEMS] = {
    "[ID|badge]", "[=laptop=]", "(token)", "(@ disk @)", "-o|key",
    "[~mail~]", "[usb]=", "(|flashlight>", "(headset)", "c[_]coffee",
    "[energy!]", "o==skate==o", "[~map~]", "[note*]",
    "[key|card]", "[#crypt#]", "[ bag ]", "[o-o tape]"      // NEW items
};

/*
   A small ASCII picture for each item. Another parallel array:
   ITEM_ART[i] goes with itemName[i], in the same order as the Item enum.
   Shown when you TAKE or EXAMINE an item.
*/
const string ITEM_ART[NUM_ITEMS] = {
// BADGE
R"ART(    .-------------.
    |  _________  |
    | |   ( )   | |
    | |   /|\   | |
    | |_________| |
    |   NETWORK   |
    |   CLOSET    |
    '-------------')ART",

// LAPTOP
R"ART(     ________________
    |  ____________  |
    | | > scan...  | |
    | | > ready_   | |
    | |____________| |
    |________________|
   /  ::::::::::::::  \
  /____________________\)ART",

// TOKEN
R"ART(      _______
     | 04271 |
     |_______|
     |  [o]  |
     |       |
      '-._.-'
        |_|)ART",

// FIREWALL_DISK
R"ART(      ____________
     /   ______   \
    |   /      \   |
    |  |  (  )  |  |
    |   \______/   |
     \____________/
     FIREWALL RULES)ART",

// VAULT_KEY
R"ART(     .---.
    /  _  \___________________
   |  (_)  ____   _   _   ____|
    \     /    |_| |_| |_|
     '---')ART",

// PRINTOUT
R"ART(     _________________
    | From: CEO       |
    | URGENT!!!       |
    | Reset your      |
    | password at:    |
    | http://3v1l.biz |
    |_________________|)ART",

// USB_DRIVE
R"ART(     ___________________
    |                   |___
    |   U S B   L O G S |[ ]|
    |___________________|___|)ART",

// FLASHLIGHT
R"ART(     ___________________       \\\
    |  [ON]             |__    ====>
    |___________________|__|     ///)ART",

// HEADSET
R"ART(        .-------.
       /         \
      |           |
    [###]       [###]
    [###]       [###]
       \
        o  (mic))ART",

// COFFEE
R"ART(       (  )   (
        )  (   )
      .--------.
      |        |__
      |  JAVA  |  |
      |        |__|
      '--------')ART",

// ENERGY_DRINK
R"ART(      .-----.
      |=====|
      | ZAP |
      |  /  |
      | /_  |
      |  /  |
      '-----')ART",

// SKATEBOARD
R"ART(     ____________________________
    (____________________________)
        (o)                (o))ART",

// MAP
R"ART(     _______________________
    |  [A]-[E]-[C]-[R]      |
    |   |   |   |   |       |
    |  [H]-[S]-[X]-[N]      |
    |   |   |   |   |       |
    |  [G]-[L]-[B]-[V]      |
    |   |   |   |   |       |
    |  [D]-[C]-[W]-[E]      |
    |_____ X = Server Room _|)ART",

// STICKY_NOTE
R"ART(     ________________
    | ~~~~ ~~~ ~~~   |
    | ~~ ~~~~~ ~~    |
    | ~~~ ~~ ~~~~ !! |
    |           _____|
    |__________/)ART",

// CISO_KEYCARD  (NEW)
R"ART(     ________________
    | EVIDENCE LOCKER|
    |  [chip]  ||||  |
    |   H A L E      |
    |________________|)ART",

// ENCRYPTED_DRIVE  (NEW)
R"ART(     ______________
    |  ##########  |
    | # 4F 2A 9C # |
    | # ENCRYPTED# |
    |  ##########  |
    |______[__]____|)ART",

// EVIDENCE_BAG  (NEW)
R"ART(     _______________
    |  EVIDENCE     |
    |  Case: ______ |
    |  Item: ______ |
    |_______________|
     \_____________/)ART",

// CCTV_TAPE  (NEW)
R"ART(     _________________
    |  .--.     .--.  |
    | ( () )---( () ) |
    |  '--'     '--'  |
    | LOBBY CAM 11:30 |
    |_________________|)ART"
};

// ---------- E. Functions ----------

/*
   Turn on ANSI color support in the Windows console.
   Newer Windows consoles understand ANSI codes, but only after the program
   asks for it with SetConsoleMode. On Mac/Linux this function does nothing
   because the #ifdef skips the code inside.
*/
void enableColors() {
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);   // the console's output "handle"
    DWORD mode = 0;                                 // will hold the current console settings
    if (GetConsoleMode(out, &mode))                 // read the settings (true if it worked)
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);  // add the color flag
#endif
}

/*
   Print a message as a big, bright banner so it stands out:

       ===========================
       >>>   TAKEN: LAPTOP   <<<
       ===========================

   A console cannot make text a bigger font size, so instead we:
     - change every letter to UPPERCASE (toupper, one char at a time)
     - use BOLD + REVERSE so the text sits on a solid color bar
     - draw a border of '=' that is sized to fit the message
*/
void showBanner(const string text, const string color) {
    string upper = text;                                     // copy so we can change it
    for (int i = 0; i < (int)upper.length(); i++)            // visit every character
        upper[i] = toupper((unsigned char)upper[i]);         // make it a capital letter

    string middle = ">>>   " + upper + "   <<<";             // the text with arrows around it
    string border(middle.length(), '=');                     // a line of '=' the same length

    cout << "\n" << color << BOLD << border << RESET << endl;            // top border
    cout << color << BOLD << REVERSE << middle << RESET << endl;         // the message bar
    cout << color << BOLD << border << RESET << endl;                    // bottom border
}

/*
   Show the items in the current room as their own highlighted section:

       [ yellow bar ]  ITEMS IN THIS ROOM
        >> laptop               [=laptop=]
       ===================================

   This makes the items easy to spot, because they no longer blend in with
   the room description and the exits.

   Parameters:
     names[]   - the itemName array (passed in from main)
     itemLoc[] - where each item is (a room number, IN_INVENTORY, or GONE)
     current   - the room the player is standing in
     hasLight  - true if the player is carrying the flashlight

   How it works:
     1. Print the title bar. BOLD + REVERSE turns it into a solid yellow bar.
     2. If the player is in the dark Garage with no flashlight, they can't
        see anything, so print a gray message instead of the items.
     3. Otherwise loop through ALL items and print the ones whose location
        equals the current room. 'found' counts how many we printed.
     4. If 'found' is still 0, the room has no items, so say so.
     5. Print a closing line so the section has a clear bottom edge.

   setw(20) pads each item name to 20 characters so the icons line up in a
   neat column. The color codes are printed BEFORE setw(), so they are not
   counted as part of the 20 characters.
*/
void showRoomItems(const string names[], const int itemLoc[], int current, bool hasLight) {
    const int SECTION_WIDTH = 45;                            // width of the bar and divider
    string title = "  ITEMS IN THIS ROOM";
    title += string(SECTION_WIDTH - title.length(), ' ');   // pad the bar to full width

    cout << "\n" << YELLOW << BOLD << REVERSE << title << RESET << endl;

    if (current == GARAGE && !hasLight) {
        cout << GRAY << "  It is pitch dark. You can't see any items without a light." << RESET << endl;
    } else {
        int found = 0;                                       // how many items we printed
        for (int i = 0; i < NUM_ITEMS; i++) {                // check all 14 items
            if (itemLoc[i] == current) {                     // is this item lying in this room?
                cout << YELLOW << BOLD << "  >> " << left << setw(20) << names[i]
                     << ITEM_ICON[i] << RESET << endl;
                found++;
            }
        }
        if (found == 0)
            cout << GRAY << "  (nothing here)" << RESET << endl;
    }

    cout << YELLOW << string(SECTION_WIDTH, '=') << RESET << endl;
}

/*
   Draw the "data stolen" progress bar.
   The fewer moves you have left, the more data the intruder has copied.
       filled = how many of the 20 boxes to fill in
   Coffee and energy drinks can push movesLeft ABOVE START_MOVES, which
   would make 'filled' negative, so we clamp it between 0 and BAR_WIDTH.
   The bar changes color as it fills: green, then yellow, then red.
*/
void showProgressBar(int movesLeft) {
    const int BAR_WIDTH = 20;                                          // 20 boxes in the bar
    int filled = (START_MOVES - movesLeft) * BAR_WIDTH / START_MOVES;  // moves used -> boxes
    if (filled < 0) filled = 0;                                        // clamp: never below 0
    if (filled > BAR_WIDTH) filled = BAR_WIDTH;                        // clamp: never above 20
    int percent = filled * 100 / BAR_WIDTH;                            // boxes -> percent

    string color = GREEN;                                              // safe by default
    if (percent >= 75)      color = RED;                               // almost out of time
    else if (percent >= 40) color = YELLOW;                            // getting worse

    cout << "Data stolen: [" << color << string(filled, '#') << RESET
         << GRAY << string(BAR_WIDTH - filled, '-') << RESET << "] "
         << color << percent << "%" << RESET << endl;
}

// Ask the player for a number between 0 and 'high'.
// Keeps asking until the input is valid. Returns 0 (Exit) if input ends,
// so the game can never get stuck in an infinite loop.
int getChoice(int high) {
    int choice;
    while (true) {                                   // repeat until we return a good number
        cout << "Enter choice (0 to exit): ";
        if (!(cin >> choice)) {                      // reading failed: the player typed letters
            if (cin.eof()) return 0;                 // no more input: exit
            cin.clear();                             // reset the error flag
            cin.ignore(numeric_limits<streamsize>::max(), '\n');  // throw away bad text
            cout << "Please enter a number." << endl;
        } else if (choice < 0 || choice > high) {    // a number, but outside the menu
            cout << "Please choose a number from 0 to " << high << "." << endl;
        } else {
            return choice;                           // valid: hand it back to the caller
        }
    }
}

// Print one menu option as "number. label", padded to a fixed width so the
// options line up in neat columns across the page.
void printOption(int number, const string label, int width) {
    cout << left << setw(width) << (to_string(number) + ". " + label);
}

// Print the main menu HORIZONTALLY (17 options including Exit, in 4 rows).
void showMainMenu() {
    /*
       Title bar for the main menu, in bright cyan and bold.
       RESET at the end turns the color off so the menu options below
       print in the normal color.
    */
    cout << "\n" << CYAN << BOLD << "============================ MAIN MENU ========================" << RESET << endl;
    // Row 1: movement
    printOption(MENU_NORTH, "North", 16);
    printOption(MENU_EAST, "East", 16);
    printOption(MENU_SOUTH, "South", 16);
    printOption(MENU_WEST, "West", 16);
    printOption(MENU_LOOK, "Look", 16);
    cout << endl;
    // Row 2: actions with items
    printOption(MENU_TAKE, "Take", 16);
    printOption(MENU_USE, "Use", 16);
    printOption(MENU_INVENTORY, "Inventory", 16);
    printOption(MENU_EXAMINE, "Examine", 16);
    printOption(MENU_MAP, "Map", 16);
    cout << endl;
    // Row 3: help and exit
    printOption(MENU_HELP, "Help", 16);
    printOption(MENU_HINT, "Hint", 16);
    printOption(MENU_EXIT, "EXIT", 16);
    // Row 4 (NEW): the murder mystery buttons
    cout << endl;
    printOption(MENU_TALK, "Talk", 16);
    printOption(MENU_NOTES, "Notes", 16);
    printOption(MENU_SEARCH, "Search", 16);
    printOption(MENU_ACCUSE, "Accuse", 16);
    /*
       Closing line under the menu. The "\n" first ends the last row of
       options (Help, Hint, EXIT), then the cyan line is printed, then one
       empty line adds space before the "Enter choice" prompt.
    */
    cout << "\n" << CYAN << BOLD << "=============================================================" << RESET << endl;
    std::cout << '\n'; // Prints an empty line
}

// Print an item sub-menu HORIZONTALLY: all 14 items, then Back (15) and Exit (0).
// 'title' says what the menu is for (Take / Use / Examine).
// Items are printed 4 per row; a loop starts a new row after every 4th option.
void showItemMenu(const string title, const string names[]) {
    cout << "\n" << CYAN << BOLD << "===== " << title
         << " ============================== WHICH ITEM? ============================"
         << RESET << endl;

    for (int i = 0; i < NUM_ITEMS; i++) {
        printOption(i + 1, names[i], 22);        // menu numbers start at 1, array at 0
        if ((i + 1) % 4 == 0) cout << endl;      // end the row after 4 options
    }
    printOption(ITEM_MENU_BACK, "BACK", 22);     // 15 = back to main menu
    printOption(MENU_EXIT, "EXIT", 22);          // 0 = exit game
    cout << endl;

    /*
       The closing divider goes AFTER the loop, so it prints only once,
       below the last row (items 13-14, BACK, and EXIT).
    */
    cout << CYAN << BOLD
         << "======================================================================="
         << RESET << endl;
}

// Show an item menu and get the player's pick.
// Returns the item index (0..NUM_ITEMS-1), PICK_BACK, or PICK_EXIT.
int pickItem(const string title, const string names[]) {
    showItemMenu(title, names);                  // draw the menu
    int pick = getChoice(ITEM_MENU_BACK);        // ask for 0..15
    if (pick == 0) return PICK_EXIT;             // 0 = quit the game
    if (pick == ITEM_MENU_BACK) return PICK_BACK; // 15 = go back
    return pick - 1;                             // menu number -> array index
}

/*
   NOTE: the original simple showMap() function was REMOVED in version 3.
   The detailed map below (showDetailedMap) replaces it everywhere.
*/

// ===========================================================================
//  NEW FUNCTIONS (everything below this line was added in this version)
// ===========================================================================

/*
   fitText: make a string EXACTLY 'width' characters long.
     - too short  -> pad the right side with spaces
     - too long   -> cut it off
   The detailed map uses this so every box has straight, even walls.
   Color codes are added AFTER fitting, so they never change the width.
*/
string fitText(const string text, int width) {
    string result = text;                                  // work on a copy
    if ((int)result.length() > width)                      // too long?
        result = result.substr(0, width);                  // keep only the first 'width' letters
    while ((int)result.length() < width)                   // too short?
        result += ' ';                                     // add spaces until it fits
    return result;
}

/*
   countItemsInRoom: how many items are lying in a given room?
   Loops over all 14 items and counts the ones whose location equals 'room'.
   Items being carried (IN_INVENTORY) or used up (GONE) never match a room
   number, so they are not counted.
*/
int countItemsInRoom(const int itemLoc[], int room) {
    int count = 0;
    for (int i = 0; i < NUM_ITEMS; i++)
        if (itemLoc[i] == room) count++;
    return count;
}

/*
   showDetailedMap: a bigger, more informative version of showMap().
   It draws all 12 rooms as boxes in the 3 x 4 grid and shows:
     - where you are            (YELLOW box, "YOU ARE HERE")
     - which doors are locked   (RED, "LOCKED", and an 'x' on the doorway)
     - the goal room            (GREEN, "GOAL")
     - how many items are left in each room ("Items: 2")
     - a compass, a legend, and a checklist of the 3 winning items

   (Version 3: the map now has 4 rows of 4 rooms = 16 rooms, shows the new
   Evidence Locker lock, marks the CISO Office as the CRIME SCENE, and adds a
   murder-case checklist at the bottom.)

   Each room box is 4 lines tall and 17 characters wide:

       +---------------+
       | Server Room   |      <- short room name
       | GOAL          |      <- status (you / locked / goal)
       | Items: 0      |      <- items still lying in the room
       +---------------+

   Between boxes, a '-' (sideways) or '|' (up/down) shows an open doorway
   and a red 'x' shows a locked one.

   Parameters:
     roomName[]  - full room names (used in the "you are in" line)
     itemLoc[]   - where every item is
     grid        - the 3 x 4 layout of room numbers
     current     - the room the player is standing in
     movesLeft   - shown in the status line
*/
void showDetailedMap(const string roomName[], const int itemLoc[],
                     const int grid[GRID_ROWS][GRID_COLS], int current, int movesLeft,
                     int cluesFound) {
    const int INNER = 15;                                   // characters between the two walls
    bool hasBadge = (itemLoc[BADGE] == IN_INVENTORY);       // can the player open the closet?
    bool hasKey   = (itemLoc[VAULT_KEY] == IN_INVENTORY);   // can the player open the vault?
    bool hasLight = (itemLoc[FLASHLIGHT] == IN_INVENTORY);  // can the player see in the garage?
    bool hasCard  = (itemLoc[CISO_KEYCARD] == IN_INVENTORY); // NEW: can the player open the Evidence Locker?

    // roomLocked[r] is true when the player could not walk into room r right now.
    bool roomLocked[NUM_ROOMS];
    for (int i = 0; i < NUM_ROOMS; i++) roomLocked[i] = false;
    if (!hasBadge) roomLocked[NETWORK_CLOSET] = true;
    if (!hasKey)   roomLocked[VAULT] = true;
    if (!hasCard)  roomLocked[EVIDENCE_LOCKER] = true;   // NEW

    cout << "\n" << CYAN << BOLD
         << "================== DETAILED BUILDING MAP ==================" << RESET << endl;
    cout << GRAY << "                         N" << endl
         << "                       W + E        (compass)" << endl
         << "                         S" << RESET << endl;

    for (int r = 0; r < GRID_ROWS; r++) {                   // one band of 4 lines per grid row
        // ---- line 1 of the band: the top wall of every box ----
        for (int c = 0; c < GRID_COLS; c++) {
            int room = grid[r][c];
            string color = WHITE;                           // normal walls are white
            if (room == current) color = YELLOW;            // your room is yellow
            else if (roomLocked[room]) color = RED;         // locked rooms are red
            cout << color << "+" << string(INNER, '-') << "+" << RESET << " ";
        }
        cout << endl;

        // ---- line 2: the room name, with '-' or 'x' doorways to the right ----
        for (int c = 0; c < GRID_COLS; c++) {
            int room = grid[r][c];
            string color = WHITE;
            if (room == current) color = YELLOW;
            else if (roomLocked[room]) color = RED;
            cout << color << "| " << BOLD << fitText(MAP_SHORT[room], INNER - 2)
                 << RESET << color << " |" << RESET;
            // doorway to the next room on the right (not after the last column)
            if (c < GRID_COLS - 1) {
                int rightRoom = grid[r][c + 1];
                if (roomLocked[room] || roomLocked[rightRoom]) cout << RED << "x" << RESET;
                else cout << GREEN << "-" << RESET;
            }
        }
        cout << endl;

        // ---- line 3: the status text for each room ----
        for (int c = 0; c < GRID_COLS; c++) {
            int room = grid[r][c];
            string color = WHITE;
            string status = "";                             // blank unless something is special
            if (room == current)         { color = YELLOW; status = "YOU ARE HERE"; }
            else if (roomLocked[room])   { color = RED;    status = (room == VAULT) ? "LOCKED:key" : (room == EVIDENCE_LOCKER) ? "LOCKED:card" : "LOCKED:badge"; }
            else if (room == SERVER_ROOM){ color = GREEN;  status = "GOAL"; }
            else if (room == GARAGE && !hasLight) { color = GRAY; status = "DARK"; }
            else if (room == CISO_OFFICE) { color = MAGENTA; status = "CRIME SCENE"; }   // NEW
            cout << color << "| " << fitText(status, INNER - 2) << " |" << RESET;
            if (c < GRID_COLS - 1) cout << " ";             // keep columns lined up with line 2
        }
        cout << endl;

        // ---- line 4: how many items are still in each room ----
        for (int c = 0; c < GRID_COLS; c++) {
            int room = grid[r][c];
            string color = WHITE;
            if (room == current) color = YELLOW;
            else if (roomLocked[room]) color = RED;
            string items;
            if (room == GARAGE && !hasLight)
                items = "Items: ?";                         // too dark to know
            else
                items = "Items: " + to_string(countItemsInRoom(itemLoc, room));
            cout << color << "| " << fitText(items, INNER - 2) << " |" << RESET;
            if (c < GRID_COLS - 1) cout << " ";
        }
        cout << endl;

        // ---- line 5: the bottom wall of every box ----
        for (int c = 0; c < GRID_COLS; c++) {
            int room = grid[r][c];
            string color = WHITE;
            if (room == current) color = YELLOW;
            else if (roomLocked[room]) color = RED;
            cout << color << "+" << string(INNER, '-') << "+" << RESET << " ";
        }
        cout << endl;

        // ---- doorways between this row and the next row ----
        if (r < GRID_ROWS - 1) {
            for (int c = 0; c < GRID_COLS; c++) {
                int upper = grid[r][c];
                int lower = grid[r + 1][c];
                string mark = (roomLocked[upper] || roomLocked[lower]) ? RED + "x" + RESET
                                                                       : GREEN + "|" + RESET;
                // 17 = width of a box; the mark sits in the middle of it
                cout << string(8, ' ') << mark << string(9, ' ');
            }
            cout << endl;
        }
    }

    // ---- legend ----
    cout << "\n" << BOLD << "LEGEND: " << RESET
         << YELLOW << "yellow = you" << RESET << "  "
         << RED << "red = locked" << RESET << "  "
         << GREEN << "green = goal / open door" << RESET << "  "
         << GRAY << "x = blocked doorway" << RESET << endl;

    // ---- goal checklist: [X] means you are carrying it ----
    cout << BOLD << "GOAL CHECKLIST (carry all 3 to the Server Room):" << RESET << endl;
    cout << "  [" << (itemLoc[LAPTOP] == IN_INVENTORY ? "X" : " ") << "] laptop         "
         << "[" << (itemLoc[TOKEN] == IN_INVENTORY ? "X" : " ") << "] admin token      "
         << "[" << (itemLoc[FIREWALL_DISK] == IN_INVENTORY ? "X" : " ") << "] firewall disk" << endl;
    cout << "  [" << (hasBadge ? "X" : " ") << "] access badge   "
         << "[" << (hasKey ? "X" : " ") << "] vault key        "
         << "[" << (hasLight ? "X" : " ") << "] flashlight" << endl;
    // NEW: the mystery and data-breach checklist
    cout << "  [" << (hasCard ? "X" : " ") << "] ciso keycard   "
         << "[" << (itemLoc[ENCRYPTED_DRIVE] == IN_INVENTORY ? "X" : " ") << "] encrypted drive  "
         << "[" << (itemLoc[CCTV_TAPE] == IN_INVENTORY ? "X" : " ") << "] cctv tape" << endl;
    cout << BOLD << "MURDER CASE: " << RESET << "clues found " << cluesFound << "/" << NUM_CLUES
         << " (need " << CLUES_NEEDED << " incriminating clues to accuse)" << endl;
    cout << "You are in: " << BOLD << roomName[current] << RESET
         << "   Moves left: " << movesLeft << endl;
}

/*
   showDoorView: a MYSTERY HOUSE style picture of the room you are in.
   Mystery House drew each room with white lines and showed the doors as
   gaps in the walls. This function does the same thing, but it looks at
   the adjacency list (exits[][]) so the drawing always matches the real
   doors:
        [ N ]  or  [ x ]   gap in a wall = a door   (green open, red locked)
        -----              solid wall (no door that way)
        :                  a door in the left/right wall

   Parameters:
     exits[][]  - the adjacency list built in main()
     roomName[] - full room names (printed inside the drawing)
     current    - the room the player is in
     hasBadge, hasKey - decide whether a door is drawn open or locked
*/
void showDoorView(const int exits[NUM_ROOMS][NUM_DIRECTIONS], const string roomName[],
                  int current, bool hasBadge, bool hasKey, bool hasCard) {
    // For each direction, work out: is there a door, and is it locked?
    bool isDoor[NUM_DIRECTIONS];
    bool isLocked[NUM_DIRECTIONS];
    for (int d = 0; d < NUM_DIRECTIONS; d++) {
        int to = exits[current][d];                         // the room on the other side
        isDoor[d] = (to != NO_EXIT);                        // a room is there, so there is a door
        isLocked[d] = (to == NETWORK_CLOSET && !hasBadge) || (to == VAULT && !hasKey)
                   || (to == EVIDENCE_LOCKER && !hasCard);   // NEW lock
    }

    // Pieces for the north and south walls: 5 characters each.
    string northGap = !isDoor[NORTH] ? WHITE + "-----" + RESET
                    : isLocked[NORTH] ? RED + "[ x ]" + RESET : GREEN + "[ N ]" + RESET;
    string southGap = !isDoor[SOUTH] ? WHITE + "-----" + RESET
                    : isLocked[SOUTH] ? RED + "[ x ]" + RESET : GREEN + "[ S ]" + RESET;

    // Pieces for the west and east walls: one character per wall row.
    string westWall = !isDoor[WEST] ? WHITE + "|" + RESET
                    : isLocked[WEST] ? RED + ":" + RESET : GREEN + ":" + RESET;
    string eastWall = !isDoor[EAST] ? WHITE + "|" + RESET
                    : isLocked[EAST] ? RED + ":" + RESET : GREEN + ":" + RESET;

    const int INNER = 27;                                    // width between the side walls
    string name = roomName[current];                         // centered name inside the room
    int leftPad = (INNER - (int)name.length()) / 2;          // spaces before the name
    int rightPad = INNER - (int)name.length() - leftPad;     // spaces after the name

    cout << "\n" << WHITE << BOLD << "   --- DOOR VIEW: " << roomName[current] << " ---" << RESET << endl;
    // top wall: 11 dashes + 5-char gap + 11 dashes = 27 wide
    cout << "      " << WHITE << "+" << string(11, '-') << RESET << northGap
         << WHITE << string(11, '-') << "+" << RESET << endl;
    cout << "      " << WHITE << "|" << string(INNER, ' ') << "|" << RESET << endl;
    // three wall rows: the doors in the side walls are drawn here
    cout << "      " << westWall << string(INNER, ' ') << eastWall << endl;
    cout << "  " << WHITE << "W" << RESET << "   " << westWall << string(leftPad, ' ') << BOLD << name
         << RESET << string(rightPad, ' ') << eastWall << "   " << WHITE << "E" << RESET << endl;
    cout << "      " << westWall << string(INNER, ' ') << eastWall << endl;
    cout << "      " << WHITE << "|" << string(INNER, ' ') << "|" << RESET << endl;
    // bottom wall
    cout << "      " << WHITE << "+" << string(11, '-') << RESET << southGap
         << WHITE << string(11, '-') << "+" << RESET << endl;
    cout << GRAY << "   [ N ] / ':' = open door   [ x ] / red ':' = locked   ----- = wall" << RESET << endl;
}

/*
   showMansion: draw the Mystery House style mansion in white.
   It is a tiny function, but putting it here means the title screen and
   any other screen can show the house with one line of code.
*/
void showMansion() {
    cout << WHITE << MYSTERY_HOUSE_ART << RESET << endl;
}

/*
   showInstructions: the full "how to play" guide, printed inside the game.
   It is shown once at start-up and again when the player picks Help (11).
   Every main-menu button is listed with a plain-English description.
*/
void showInstructions() {
    cout << "\n" << CYAN << BOLD
         << "=================== HOW TO PLAY MIDNIGHT BREACH ===================" << RESET << endl;
    cout << BOLD << "THE TWO GOALS" << RESET << endl;
    cout << "  1) STOP THE BREACH: carry the LAPTOP, ADMIN TOKEN, and FIREWALL DISK" << endl;
    cout << "     to the SERVER ROOM and USE the laptop. This ends the game (a win)." << endl;
    cout << "     You have 60 moves before the 'Data stolen' bar hits 100%." << endl;
    cout << "  2) SOLVE THE MURDER: CISO Dr. Victor Hale was killed tonight. Collect" << endl;
    cout << "     clues, then ACCUSE the killer BEFORE you lock the intruder out." << endl;

    cout << "\n" << BOLD << "HOW TO PICK AN OPTION" << RESET << endl;
    cout << "  Type the NUMBER next to an option and press Enter." << endl;
    cout << "  Option 0 is always EXIT. Wrong input just asks you again." << endl;

    cout << "\n" << BOLD << "THE MAIN MENU BUTTONS" << RESET << endl;
    cout << "  " << GREEN << "1 North  2 East  3 South  4 West" << RESET
         << "  Walk through a door. Each step costs 1 move." << endl;
    cout << "  " << GREEN << "5 Look" << RESET << "       Redraw the room picture and the Mystery House door view." << endl;
    cout << "  " << GREEN << "6 Take" << RESET << "       Pick up an item in this room (opens the item list)." << endl;
    cout << "  " << GREEN << "7 Use" << RESET << "        Use an item you carry (opens the item list)." << endl;
    cout << "  " << GREEN << "8 Inventory" << RESET << "  List everything you are carrying." << endl;
    cout << "  " << GREEN << "9 Examine" << RESET << "    Look closely at an item (carried or in the room)." << endl;
    cout << "  " << GREEN << "10 Map" << RESET << "       Show the detailed building map (16 rooms)." << endl;
    cout << "  " << GREEN << "11 Help" << RESET << "      Show these instructions again." << endl;
    cout << "  " << GREEN << "12 Hint" << RESET << "      Get a clue about what to do next (free)." << endl;
    cout << "  " << MAGENTA << "13 Talk" << RESET << "      Talk to a suspect who is in the same room (free)." << endl;
    cout << "  " << MAGENTA << "14 Notes" << RESET << "     Open your case notebook: clues found and suspects (free)." << endl;
    cout << "  " << MAGENTA << "15 Search" << RESET << "    Search the room for hidden clues (costs 1 move)." << endl;
    cout << "  " << MAGENTA << "16 Accuse" << RESET << "    Name the killer. Needs 4 incriminating clues." << endl;
    cout << "                A wrong accusation costs 5 moves. A right one scores +100." << endl;
    cout << "  " << RED << "0 EXIT" << RESET << "       Quit the game from any menu." << endl;

    cout << "\n" << BOLD << "THE ITEM AND SUSPECT MENUS" << RESET << endl;
    cout << "  Item menus: 1-18 pick an item, 19 = BACK, 0 = EXIT." << endl;
    cout << "  Suspect menus (Talk / Accuse): 1-8 pick a person, 9 = BACK, 0 = EXIT." << endl;

    cout << "\n" << BOLD << "TIPS" << RESET << endl;
    cout << "  * The Network Closet needs the access badge. The Vault needs the vault key." << endl;
    cout << "    The Evidence Locker needs the CISO keycard." << endl;
    cout << "  * The Garage is dark: you need the flashlight to see or take anything there." << endl;
    cout << "  * Coffee gives +3 moves, the energy drink +5, and the skateboard makes" << endl;
    cout << "    every other step free. Taking items scores points; spare moves score a bonus." << endl;
    cout << "  * Data branch: carry the laptop and token to the Data Center and USE the" << endl;
    cout << "    encrypted drive to recover the stolen data (+30 points, +4 moves)." << endl;
    cout << "  * Every new clue is worth +10 points. Check Notes (14) to review them." << endl;
    cout << CYAN << BOLD
         << "===================================================================" << RESET << endl;
}

// ===========================================================================
//  MURDER MYSTERY FUNCTIONS (added in version 3)
// ===========================================================================

/*
   addClue: record a new clue in the notebook.
     clueFound[]  - the notebook (true = you have this clue)
     clue         - which clue (a Clue enum value)
     score        - the player's score. The & means this is a REFERENCE: the
                    function changes the caller's real score variable instead
                    of changing a copy. This is how a function can "return"
                    more than one thing.
     clueName[]   - names of the clues, used in the banner
   Returns true if the clue was NEW (and prints a banner + gives +10 points),
   or false if you already had it (nothing happens).
*/
bool addClue(bool clueFound[], int clue, int &score, const string clueName[]) {
    if (clueFound[clue]) return false;            // already in the notebook
    clueFound[clue] = true;                       // write it down
    score += 10;                                  // clues are worth points
    showBanner("New clue: " + clueName[clue], MAGENTA);
    return true;
}

/*
   countClues: count how many of the first 'howMany' clues you have.
   countClues(found, NUM_INCRIMINATING) counts the evidence against the killer;
   countClues(found, NUM_CLUES) counts every clue.
*/
int countClues(const bool clueFound[], int howMany) {
    int count = 0;
    for (int i = 0; i < howMany; i++)
        if (clueFound[i]) count++;
    return count;
}

/*
   showRoomPeople: list the suspects standing in the current room, like the
   ITEMS section but for people. Loops over all 8 suspects and prints the
   ones whose suspectRoom equals the current room.
*/
void showRoomPeople(const string names[], const string roles[], const int suspectRoom[], int current) {
    cout << MAGENTA << BOLD << "People here:" << RESET;
    int found = 0;
    for (int i = 0; i < NUM_SUSPECTS; i++) {
        if (suspectRoom[i] == current) {
            cout << " " << MAGENTA << names[i] << " (" << roles[i] << ")" << RESET;
            found++;
        }
    }
    if (found == 0) cout << GRAY << " nobody" << RESET;
    cout << endl;
}

// Print the suspect sub-menu HORIZONTALLY: 8 suspects, then Back (9) and Exit (0).
// That is 10 numbered options, so it follows the "at least 10 options" rule.
void showSuspectMenu(const string title, const string names[]) {
    cout << "\n" << CYAN << BOLD << "===== " << title
         << " ============================ WHICH SUSPECT? ===========================" << RESET << endl;
    for (int i = 0; i < NUM_SUSPECTS; i++) {
        printOption(i + 1, names[i], 22);
        if ((i + 1) % 4 == 0) cout << endl;
    }
    printOption(SUSPECT_MENU_BACK, "BACK", 22);
    printOption(MENU_EXIT, "EXIT", 22);
    cout << endl;
    cout << CYAN << BOLD
         << "======================================================================="
         << RESET << endl;
}

// Show the suspect menu and get the pick: a suspect index, PICK_BACK, or PICK_EXIT.
int pickSuspect(const string title, const string names[]) {
    showSuspectMenu(title, names);
    int pick = getChoice(SUSPECT_MENU_BACK);
    if (pick == 0) return PICK_EXIT;
    if (pick == SUSPECT_MENU_BACK) return PICK_BACK;
    return pick - 1;
}

/*
   showNotebook: the CASE NOTES screen (menu option 14).
   Part 1 lists all 10 clues: found ones show their full text, unfound ones
   show "???". Part 2 lists the 8 suspects. A suspect whose alibi clue you
   found (the CFO and the Help Desk lead) is marked CLEARED.
*/
void showNotebook(const string clueName[], const string clueText[], const bool clueFound[],
                  const string sName[], const string sRole[], const int sClue[]) {
    cout << "\n" << MAGENTA << BOLD
         << "======================= CASE NOTES: DR. HALE =======================" << RESET << endl;
    cout << BOLD << "CLUES (" << countClues(clueFound, NUM_CLUES) << "/" << NUM_CLUES << ")" << RESET << endl;
    for (int i = 0; i < NUM_CLUES; i++) {
        if (clueFound[i])
            cout << GREEN << "  [X] " << RESET << BOLD << clueName[i] << RESET << ": " << clueText[i] << endl;
        else
            cout << GRAY << "  [ ] ???" << RESET << endl;
    }
    cout << "\n" << BOLD << "SUSPECTS" << RESET << endl;
    for (int i = 0; i < NUM_SUSPECTS; i++) {
        bool cleared = (sClue[i] == CLUE_CFO || sClue[i] == CLUE_HELPDESK) && clueFound[sClue[i]];
        cout << "  " << left << setw(14) << sName[i] << setw(18) << sRole[i];
        if (cleared) cout << GREEN << "CLEARED" << RESET;
        else         cout << GRAY << "unknown" << RESET;
        cout << endl;
    }
    cout << "Evidence against the killer: " << countClues(clueFound, NUM_INCRIMINATING)
         << " of " << CLUES_NEEDED << " needed to accuse." << endl;
}

/*
   showCaseBriefing: the story page shown right after the instructions.
   It sets up the mystery and lists the 8 suspects.
*/
void showCaseBriefing(const string names[], const string roles[]) {
    cout << "\n" << RED << BOLD
         << "========================== CASE FILE ==============================" << RESET << endl;
    cout << "  11:40 PM  CISO Dr. Victor Hale warns the board: 'Someone is inside" << endl;
    cout << "            our network and copying customer data.'" << endl;
    cout << "  12:05 AM  Hale is found dead in his office. A mug lies tipped over." << endl;
    cout << "  12:10 AM  The data theft is still running. You are the only analyst" << endl;
    cout << "            on duty. Stop the breach AND find the killer." << endl;
    cout << "\n" << BOLD << "THE SUSPECTS (all eight are still in the building):" << RESET << endl;
    for (int i = 0; i < NUM_SUSPECTS; i++)
        cout << "  " << i + 1 << ". " << left << setw(14) << names[i] << roles[i] << endl;
    cout << "\n" << GRAY << "Tip: use Talk (13) and Search (15), and read your Notes (14)." << RESET << endl;
    cout << RED << BOLD
         << "===================================================================" << RESET << endl;
}

/*
   showMysteryHint: a second hint line about the murder case. It looks at
   which clues you already have and points at the next useful step.
   (The first hint line, about the breach, is the original hint chain.)
*/
void showMysteryHint(const bool clueFound[], bool caseSolved) {
    int proof = countClues(clueFound, NUM_INCRIMINATING);
    if (caseSolved)
        cout << MAGENTA << "Case hint: the murder is solved. Finish the breach!" << RESET << endl;
    else if (!clueFound[CLUE_FRAGMENT])
        cout << MAGENTA << "Case hint: Dr. Hale died in the CISO Office, south of the Lobby. Search it." << RESET << endl;
    else if (!clueFound[CLUE_GUARD])
        cout << MAGENTA << "Case hint: the night guard in the Lobby saw something. Talk to him." << RESET << endl;
    else if (!clueFound[CLUE_DOOR_LOG])
        cout << MAGENTA << "Case hint: search the Data Center, south of the Garage." << RESET << endl;
    else if (!clueFound[CLUE_RECEIPT])
        cout << MAGENTA << "Case hint: someone bought two coffees. Search the Break Room." << RESET << endl;
    else if (proof < CLUES_NEEDED)
        cout << MAGENTA << "Case hint: use the USB drive in the Server Room, or the CCTV tape in the Security Office." << RESET << endl;
    else
        cout << MAGENTA << "Case hint: you have enough evidence. Choose Accuse (16)." << RESET << endl;
}

// ---------- F. main(): where the game runs ----------
int main() {
    // ---------- Parallel arrays: rooms (index with the Room enum) ----------
    // "Parallel" means roomName[3] and roomDesc[3] both describe room number 3
    // (the Break Room). The same index in every room array is the same room.
    string roomName[NUM_ROOMS] = {
        "Security Office", "Server Room", "Network Closet", "Break Room",
        "Archive", "Executive Office", "Lobby", "Parking Garage",
        "Roof", "Vault", "Conference Room", "Help Desk",
        "Data Center", "CISO Office", "Loading Dock", "Evidence Locker"   // NEW rooms
    };
    string roomDesc[NUM_ROOMS] = {
        "Monitors flash red: UNAUTHORIZED LOGIN DETECTED.",
        "Rows of servers. One terminal is streaming data to an unknown address.",
        "A cramped closet of switches and cables. A safe sits open.",
        "A quiet break room. A vending machine hums in the corner.",
        "Dusty shelves of old records and unused equipment.",
        "A plush office. The CEO's computer is still logged in.",
        "A marble lobby. The front desk is empty.",
        "A concrete garage with flickering lights.",
        "A windy rooftop covered in antennas and satellite dishes.",
        "A steel vault. Backup disks sit in numbered slots.",
        "A long table with chairs pushed back in a hurry.",
        "Headsets and half-finished tickets cover the desks.",
        // NEW rooms
        "Cold air and humming racks of backup drives. A dusty tape player sits on a shelf.",
        "Dr. Victor Hale, the CISO, lies motionless by his desk. A mug is tipped on its side.",
        "A drafty loading dock with roll-up doors and stacked crates.",
        "Rows of numbered lockers and sealed evidence bags. A locked cage holds a drive."
    };

    // ---------- Parallel arrays: items (index with the Item enum) ----------
    // itemName[LAPTOP], itemDesc[LAPTOP], itemUseText[LAPTOP], ITEM_ART[LAPTOP]
    // and ITEM_ICON[LAPTOP] all describe the laptop.
    string itemName[NUM_ITEMS] = {
        "access badge", "laptop", "admin token", "firewall disk",
        "vault key", "phishing printout", "usb drive", "flashlight",
        "headset", "coffee", "energy drink", "skateboard", "building map",
        "sticky note",
        "ciso keycard", "encrypted drive", "evidence bag", "cctv tape"       // NEW items
    };
    // What you read when you EXAMINE an item.
    string itemDesc[NUM_ITEMS] = {
        "A badge marked 'NETWORK CLOSET ACCESS'.",
        "A security laptop with incident-response tools installed.",
        "A hardware token that holds the admin lockout key.",
        "A disk labeled 'FIREWALL RULES - RESTORE'.",
        "A heavy steel key stamped 'VAULT'.",
        "A printed email: 'Urgent! Reset your password at this link.'",
        "A USB drive that can save the server activity logs.",
        "A heavy flashlight with fresh batteries.",
        "A headset. Faint IT chatter plays in the earpiece.",
        "A hot coffee. It might buy you some time.",
        "A cold energy drink. Big boost, short crash.",
        "A skateboard. Every other move is free while you carry it.",
        "A folded map of the whole building.",
        "A sticky note in messy handwriting.",
        "Dr. Hale's keycard, stamped 'EVIDENCE LOCKER ACCESS'.",
        "A drive marked 'CUSTOMER RECORDS - ENCRYPTED'. The stolen data is on it.",
        "A clear evidence bag with a blank label.",
        "A CCTV tape labeled 'LOBBY CAM 11:30 PM'."
    };
    // What happens when you use each item (special cases are handled in the code)
    string itemUseText[NUM_ITEMS] = {
        "You wave the badge around. It only works on the closet door.",
        "The laptop needs the Server Room, a token, and a firewall disk.",
        "The token needs a laptop to plug into.",
        "The disk needs a laptop to load it.",
        "You turn the key over. It must fit the vault door.",
        "The email came from the CEO's account. The attacker has CEO credentials.",
        "You turn the USB drive over. Try the Server Room.",
        "You click on the flashlight. The shadows retreat.",
        "IT chatter: 'The firewall disk is locked in the Vault.'",
        "You sip the coffee. Slightly better.",
        "You pop the can. Zoom!",
        "Just keep it with you. Every other move will be free.",
        "You unfold the map.",
        "Note: 'Vault key is in the Parking Garage. Bring a light!'",
        "The keycard fits the Evidence Locker door.",
        "It needs a laptop and an admin token in the Data Center to decrypt.",
        "Use it in the CISO Office after you find the mug.",
        "You need a tape player. Try the Security Office."
    };
    // Where each item starts: a room number, IN_INVENTORY, or GONE
    // (itemLoc[i] is the one array that CHANGES while you play.)
    int itemLoc[NUM_ITEMS] = {
        ARCHIVE, SECURITY_OFFICE, NETWORK_CLOSET, VAULT,
        GARAGE, BREAK_ROOM, EXEC_OFFICE, HELP_DESK,
        HELP_DESK, BREAK_ROOM, ROOF, LOBBY, CONF_ROOM,
        CONF_ROOM,
        CISO_OFFICE, EVIDENCE_LOCKER, LOADING_DOCK, DATA_CENTER     // NEW items start here
    };

    // ---------- NEW: murder mystery data (parallel arrays again) ----------
    // The 8 suspects. suspectName[MARCUS], suspectRole[MARCUS], suspectRoom[MARCUS],
    // suspectClue[MARCUS] and suspectTalk[MARCUS] all describe Marcus Cole.
    string suspectName[NUM_SUSPECTS] = {
        "Marcus Cole", "Diane Reyes", "Priya Nair", "Gordon Pike",
        "Elena Voss", "Tomas Reed", "Wei Zhang", "Sam Ortiz"
    };
    string suspectRole[NUM_SUSPECTS] = {
        "Network Engineer", "CFO", "Help Desk Lead", "Night Guard",
        "Board Member", "Janitor", "Archivist", "Intern"
    };
    // The room each suspect stands in (they never move, so talk to them there).
    int suspectRoom[NUM_SUSPECTS] = {
        BREAK_ROOM, EXEC_OFFICE, HELP_DESK, LOBBY,
        CONF_ROOM, LOADING_DOCK, ARCHIVE, ROOF
    };
    // The clue you earn the first time you talk to them (NO_CLUE = none).
    int suspectClue[NUM_SUSPECTS] = {
        CLUE_ALIBI, CLUE_CFO, CLUE_HELPDESK, CLUE_GUARD,
        NO_CLUE, NO_CLUE, NO_CLUE, NO_CLUE
    };
    // What each suspect says.
    string suspectTalk[NUM_SUSPECTS] = {
        "I was in the Break Room all night. Poor Victor... I never left. Ask anyone.",
        "I was on a recorded board call from 11:30 to 12:30. Victor and I fought about the budget, but I would never hurt him.",
        "Tickets all night. Check my log: 47 open and I answered every one. Victor wanted me gone, sure, but murder? No.",
        "Around 11:50 I saw Marcus walking toward the CISO office carrying two mugs. I thought nothing of it until now.",
        "I left at ten. Victor texted me: 'Someone is inside the network.' That was his last message.",
        "I mop the Loading Dock at midnight. There is an old tape player in the Data Center, and nobody ever asks me anything.",
        "Dr. Hale asked me for the old access records. He was the only person who ever visited the Archive.",
        "I only came up to the Roof for signal. Marcus asked me for the Wi-Fi password at 11:15. He seemed nervous."
    };

    // The 10 clues: a short name, the full text, and the room where Search finds it
    // (NO_CLUE means it is earned another way: Talk, Use, or an item).
    string clueName[NUM_CLUES] = {
        "Torn badge fragment", "Poisoned mug", "Door access log", "Server logs",
        "Vending receipt", "CCTV tape", "Guard testimony", "CFO alibi",
        "Help Desk alibi", "Marcus's alibi"
    };
    string clueText[NUM_CLUES] = {
        "A torn badge fragment at the crime scene reads '...COLE'.",
        "A mug on Hale's desk holds a bitter residue. The base is stamped BREAK ROOM.",
        "Door log: badge M. COLE opened the CISO Office at 11:52 PM.",
        "Server logs: the data siphon ran from the account 'mcole'.",
        "A vending receipt: two coffees bought at 11:49 PM in the Break Room.",
        "CCTV: Marcus leaves the Break Room at 11:49 PM carrying two mugs.",
        "Gordon saw Marcus carrying two mugs toward the CISO Office around 11:50.",
        "Diane was on a recorded board call 11:30-12:30. She is cleared.",
        "Priya's ticket log shows she worked tickets all night. She is cleared.",
        "Marcus claims he never left the Break Room all night."
    };
    int clueRoom[NUM_CLUES] = {
        CISO_OFFICE, CISO_OFFICE, DATA_CENTER, NO_CLUE,
        BREAK_ROOM, NO_CLUE, NO_CLUE, NO_CLUE, NO_CLUE, NO_CLUE
    };
    bool clueFound[NUM_CLUES];                         // the notebook: true = found
    for (int i = 0; i < NUM_CLUES; i++) clueFound[i] = false;

    // ---------- 2D array: the building layout (4 rows x 4 columns) ----------
    // grid[row][column] holds a ROOM number. Reading it like a table:
    //     col 0       col 1        col 2         col 3
    //     Archive     Exec Office  Conf Room     Roof            <- row 0
    //     Help Desk   Security Off Server Room   Network Closet  <- row 1
    //     Garage      Lobby        Break Room    Vault           <- row 2
    //     Data Center CISO Office  Loading Dock  Evid. Locker    <- row 3 (NEW)
    const int grid[GRID_ROWS][GRID_COLS] = {
        { ARCHIVE,   EXEC_OFFICE,     CONF_ROOM,   ROOF           },
        { HELP_DESK, SECURITY_OFFICE, SERVER_ROOM, NETWORK_CLOSET },
        { GARAGE,    LOBBY,           BREAK_ROOM,  VAULT          },
        // NEW 4th row: the lower level
        { DATA_CENTER, CISO_OFFICE,   LOADING_DOCK, EVIDENCE_LOCKER }
    };

    // ---------- Adjacency list (2D array) built from the grid ----------
    // exits[from_room][direction] = to_room, or NO_EXIT (-1)
    // Example: exits[SERVER_ROOM][WEST] is SECURITY_OFFICE.
    int exits[NUM_ROOMS][NUM_DIRECTIONS];
    // Step 1: start with NO door anywhere.
    for (int r = 0; r < NUM_ROOMS; r++)
        for (int d = 0; d < NUM_DIRECTIONS; d++)
            exits[r][d] = NO_EXIT;

    // Step 2: walk over the grid. For each room, if there is a neighbor in
    // a direction (we are not on the edge of the grid), write that neighbor
    // into the room's exits. 'r > 0' means "there is a row above me", etc.
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            int room = grid[r][c];
            if (r > 0)             exits[room][NORTH] = grid[r - 1][c];   // row above
            if (c < GRID_COLS - 1) exits[room][EAST]  = grid[r][c + 1];   // column to the right
            if (r < GRID_ROWS - 1) exits[room][SOUTH] = grid[r + 1][c];   // row below
            if (c > 0)             exits[room][WEST]  = grid[r][c - 1];   // column to the left
        }
    }

    // ---------- Game state ----------
    // These variables are the "memory" of the game while it runs.
    int current = SECURITY_OFFICE;    // the room the player is in
    int movesLeft = START_MOVES;      // moves left before the breach completes
    int stepCount = 0;                // counts moves (used by the skateboard)
    int score = 0;                    // points earned
    bool logsSaved = false;           // true after the USB drive saves the logs (only once)
    // NEW state for the mystery and the data branch
    bool caseSolved = false;          // true after a correct accusation
    bool dataRecovered = false;       // true after the encrypted drive is decrypted
    bool bagged = false;              // true after the mug is put in the evidence bag
    bool event1 = false, event2 = false, event3 = false;   // story events already shown?
    bool playing = true, won = false, newRoom = true;
    // playing = keep looping?   won = did the laptop win the game?
    // newRoom = did we just walk in (clear the screen and draw the picture)?
    /*
       freeMove remembers that the LAST move was free (skateboard).
       We can't print the "free move" message right when it happens,
       because the screen clears when the next room is drawn and the
       message would be wiped. So we set this flag instead, and the top of
       the game loop prints the message AFTER the clear, then resets it.
    */
    bool freeMove = false;

    enableColors();                   // needed for colors on Windows

    // ---------- Title screen ----------
    cout << CLEAR_SCREEN;
    cout << CYAN << BOLD << TITLE_ART << RESET << endl;
    // NEW: the Mystery House style mansion, drawn in white line art.
    showMansion();
    cout << "\nAn intruder is stealing company data. Stop them before time runs out!" << endl;
    cout << "Goal: get the laptop, admin token, and firewall disk to the Server Room." << endl;

    /*
       Wait for Enter before starting. Without this pause, the screen clear
       at the start of the game loop would wipe the title right away.
    */
    cout << "\n" << YELLOW << "Press Enter to begin..." << RESET;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    // NEW: show the full how-to-play page, then wait for Enter again.
    cout << CLEAR_SCREEN;
    showInstructions();
    cout << "\n" << YELLOW << "Press Enter to read the case file..." << RESET;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    // NEW: the murder mystery briefing, then one more pause.
    cout << CLEAR_SCREEN;
    showCaseBriefing(suspectName, suspectRole);
    cout << "\n" << YELLOW << "Press Enter to start the game..." << RESET;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    // ---------- Main game loop ----------
    // Each pass through this loop is one "turn": draw the screen, show the
    // menu, read one choice, and carry it out. The loop ends when the player
    // quits (playing = false), wins (playing = false), or movesLeft hits 0.
    while (playing && movesLeft > 0) {
        // Recomputed every turn: does the player hold the flashlight right now?
        bool hasLight = (itemLoc[FLASHLIGHT] == IN_INVENTORY);

        /*
           When the player walks into a new room, clear the screen so each
           room feels like its own "page" instead of one long scroll.
           Other actions (Take, Inventory, etc.) do NOT clear, so their
           messages stay on screen until the player moves.
        */
        if (newRoom) cout << CLEAR_SCREEN;

        // Status line: room name, moves left, and score.
        cout << "\n" << BOLD << WHITE << "--- " << roomName[current] << RESET
             << " (moves left: " << movesLeft << " | score: " << score << ") ---" << endl;
        // Draw the "data stolen" bar every turn so the player sees time running out.
        showProgressBar(movesLeft);

        /*
           Draw the room's picture only when first entering the room.
           ROOM_COLOR[current] picks this room's color from the parallel
           array, so each room's picture has its own color. RESET after
           the picture keeps the color from spilling onto the text below.
        */
        if (newRoom) {
            cout << ROOM_COLOR[current] << ROOM_ART[current] << RESET << endl;
            newRoom = false;
        }
        // Show the skateboard message now that the screen has been cleared.
        if (freeMove) {
            cout << GREEN << "You glide on the skateboard. That move was free!" << RESET << endl;
            freeMove = false;
        }
        cout << roomDesc[current] << endl;

        /*
           Show the items in their own highlighted section so they are easy
           to find. The darkness check for the Garage is now inside
           showRoomItems().
        */
        showRoomItems(itemName, itemLoc, current, hasLight);
        // NEW: also show which suspects are standing in this room.
        showRoomPeople(suspectName, suspectRole, suspectRoom, current);

        // Print the exits by walking the adjacency list for the current room.
        cout << "Exits:";
        bool hasExits = false;
        for (int d = 0; d < NUM_DIRECTIONS; d++)     // show available exits
            if (exits[current][d] != NO_EXIT) {
                cout << " " << GREEN << DIR_NAMES[d] << RESET;   // exits in green = "you can go here"
                hasExits = true;
            }
        if (!hasExits) cout << " none";
        cout << endl;

        /*
           Warnings get "louder" as time runs out:
             12 or fewer moves -> yellow warning
              5 or fewer moves -> bold red CRITICAL warning
           The <= 5 check must come FIRST, because 5 is also <= 12.
        */
        if (movesLeft <= 5)
            cout << RED << BOLD << "!! CRITICAL: transfer 95% complete !!" << RESET << endl;
        else if (movesLeft <= 12)
            cout << YELLOW << "WARNING: intruder is copying more data..." << RESET << endl;

        /*
           NEW - story events. Each one fires ONCE when the moves drop to a
           certain number. The flags (event1..3) remember that it already
           happened, so the message never repeats.
        */
        if (movesLeft <= 45 && !event1) {
            event1 = true;
            cout << MAGENTA << "The lights flicker. Somewhere below you, a door slams." << RESET << endl;
        }
        if (movesLeft <= 30 && !event2) {
            event2 = true;
            cout << MAGENTA << "A phone rings in the CISO Office. Nobody answers it." << RESET << endl;
        }
        if (movesLeft <= 15 && !event3) {
            event3 = true;
            cout << MAGENTA << "Your radio crackles: 'The thief is still in the building.'" << RESET << endl;
        }

        // Show the menu and get the player's choice
        showMainMenu();
        int choice = getChoice(MAIN_MENU_MAX);

        // One big if / else-if chain: each branch handles one menu number.
        if (choice == MENU_EXIT) {                            // exit
            playing = false;

        } else if (choice >= MENU_NORTH && choice <= MENU_WEST) {   // movement
            // Menu numbers 1..4 line up with the Direction enum 0..3, so
            // (choice - MENU_NORTH) is the direction index into exits[][].
            int next = exits[current][choice - MENU_NORTH];   // look up the adjacency list
            // Blocked moves are printed in red so the player notices them.
            if (next == NO_EXIT) {
                cout << RED << "You can't go that way." << RESET << endl;
            } else if (next == NETWORK_CLOSET && itemLoc[BADGE] != IN_INVENTORY) {
                cout << RED << "The closet door is locked. It needs an access badge." << RESET << endl;
            } else if (next == VAULT && itemLoc[VAULT_KEY] != IN_INVENTORY) {
                cout << RED << "The vault is locked. It needs a vault key." << RESET << endl;
            } else if (next == EVIDENCE_LOCKER && itemLoc[CISO_KEYCARD] != IN_INVENTORY) {
                // NEW lock
                cout << RED << "The evidence locker is locked. It needs the CISO keycard." << RESET << endl;
            } else {
                current = next;                           // the move is allowed: change rooms
                newRoom = true;                           // redraw the new room next turn
                stepCount++;                              // count this step
                // With the skateboard, every 2nd step is free (no move spent).
                if (itemLoc[SKATEBOARD] == IN_INVENTORY && stepCount % 2 == 0)
                    freeMove = true;                  // don't print yet; see the freeMove note above
                else
                    movesLeft--;
            }

        } else if (choice == MENU_LOOK) {                     // look
            // Redraw the room picture in the same color as when you entered.
            cout << ROOM_COLOR[current] << ROOM_ART[current] << RESET << endl;
            // NEW: also draw the Mystery House style door view for this room.
            showDoorView(exits, roomName, current,
                         itemLoc[BADGE] == IN_INVENTORY, itemLoc[VAULT_KEY] == IN_INVENTORY,
                         itemLoc[CISO_KEYCARD] == IN_INVENTORY);

        } else if (choice == MENU_TAKE) {                     // take
            int item = pickItem("TAKE", itemName);            // open the item menu
            if (item == PICK_EXIT) {
                playing = false;
            } else if (item >= 0) {                           // a real item (not BACK)
                if (current == GARAGE && !hasLight) {
                    cout << "It's too dark to find anything." << endl;
                } else if (itemLoc[item] == current) {        // is the item in THIS room?
                    itemLoc[item] = IN_INVENTORY;             // pick it up
                    score += 5;
                    /*
                       Show a bright green banner, then the item's picture.
                       "Taken: " + itemName[item] joins two strings into one
                       message, such as "Taken: laptop". showBanner() turns
                       it into capitals with a border around it.
                       ITEM_ART[item] is the picture that matches this item,
                       because ITEM_ART is in the same order as itemName.
                    */
                    showBanner("Taken: " + itemName[item], GREEN);
                    cout << YELLOW << ITEM_ART[item] << RESET << endl;
                } else {
                    cout << "You don't see that here." << endl;
                }
            }

        } else if (choice == MENU_USE) {                      // use
            int item = pickItem("USE", itemName);
            if (item == PICK_EXIT) {
                playing = false;
            } else if (item >= 0) {
                if (itemLoc[item] != IN_INVENTORY) {          // you can only use what you carry
                    cout << "You aren't carrying that." << endl;
                } else if (item == LAPTOP) {
                    // Winning move: needs the Server Room, token, and disk
                    if (current != SERVER_ROOM) {
                        cout << "The laptop shows 'No secure connection'. Try the Server Room." << endl;
                    } else if (itemLoc[TOKEN] != IN_INVENTORY) {
                        cout << "The laptop asks for an admin token." << endl;
                    } else if (itemLoc[FIREWALL_DISK] != IN_INVENTORY) {
                        cout << "The laptop asks for the firewall disk." << endl;
                    } else {
                        cout << "You plug in the token, load the firewall disk," << endl;
                        cout << "and run the lockout script..." << endl;
                        score += 50;
                        won = true;
                        playing = false;
                    }
                } else if (item == USB_DRIVE) {
                    // Saving the logs is worth points, but only once.
                    if (current == SERVER_ROOM && !logsSaved) {
                        logsSaved = true;
                        score += 20;
                        cout << GREEN << "You save the server logs as evidence. +20 points." << RESET << endl;
                        // NEW: the logs reveal which account stole the data.
                        addClue(clueFound, CLUE_SERVER_LOG, score, clueName);
                    } else {
                        cout << "Nothing to copy here. Try the Server Room." << endl;
                    }
                } else if (item == COFFEE) {
                    itemLoc[COFFEE] = GONE;                   // used up
                    movesLeft += 3;
                    cout << GREEN << "You feel sharper. +3 moves." << RESET << endl;
                } else if (item == ENERGY_DRINK) {
                    itemLoc[ENERGY_DRINK] = GONE;             // used up
                    movesLeft += 5;
                    cout << GREEN << "Zoom! +5 moves." << RESET << endl;
                } else if (item == MAP) {
                    // The old showMap() was removed; the detailed map is the only map now.
                    showDetailedMap(roomName, itemLoc, grid, current, movesLeft,
                                    countClues(clueFound, NUM_CLUES));
                } else if (item == ENCRYPTED_DRIVE) {
                    // NEW - data branch: decrypt the stolen data.
                    if (current != DATA_CENTER) {
                        cout << "You need a laptop in the Data Center to decrypt this." << endl;
                    } else if (itemLoc[LAPTOP] != IN_INVENTORY || itemLoc[TOKEN] != IN_INVENTORY) {
                        cout << "Decrypting needs the laptop AND the admin token." << endl;
                    } else if (dataRecovered) {
                        cout << "You already restored the stolen data." << endl;
                    } else {
                        dataRecovered = true;
                        score += 30;
                        movesLeft += 4;
                        cout << GREEN << "The drive decrypts. The stolen customer data is restored!" << RESET << endl;
                        cout << GREEN << "+30 points and +4 moves: the intruder loses time." << RESET << endl;
                    }
                } else if (item == EVIDENCE_BAG) {
                    // NEW - bag the poisoned mug at the crime scene.
                    if (current == CISO_OFFICE && clueFound[CLUE_MUG] && !bagged) {
                        bagged = true;
                        score += 10;
                        cout << GREEN << "You bag the mug as evidence. +10 points." << RESET << endl;
                    } else {
                        cout << "Nothing to bag here. Search the CISO Office first." << endl;
                    }
                } else if (item == CCTV_TAPE) {
                    // NEW - needs the Security Office monitors.
                    if (current == SECURITY_OFFICE) {
                        cout << CYAN << "The tape plays: Marcus leaves the Break Room at 11:49 PM, two mugs in hand." << RESET << endl;
                        addClue(clueFound, CLUE_CCTV, score, clueName);
                    } else {
                        cout << "You need a tape player. Try the Security Office." << endl;
                    }
                } else {
                    cout << itemUseText[item] << endl;        // normal use message
                }
            }

        } else if (choice == MENU_INVENTORY) {                // inventory
            cout << "You carry:" << endl;
            bool any = false;                                 // did we find at least one item?
            for (int i = 0; i < NUM_ITEMS; i++)
                if (itemLoc[i] == IN_INVENTORY) {
                    cout << "  " << left << setw(20) << itemName[i] << ITEM_ICON[i] << endl;
                    any = true;
                }
            if (!any) cout << "  nothing" << endl;

        } else if (choice == MENU_EXAMINE) {                  // examine
            int item = pickItem("EXAMINE", itemName);
            if (item == PICK_EXIT) {
                playing = false;
            } else if (item >= 0) {
                /*
                   You can examine an item if you are carrying it OR it is
                   in the room with you. We show the item's picture in
                   yellow, then its name in bold, then its description.
                */
                if (itemLoc[item] == IN_INVENTORY || itemLoc[item] == current) {
                    cout << YELLOW << ITEM_ART[item] << RESET << endl;
                    cout << BOLD << itemName[item] << ": " << RESET << itemDesc[item] << endl;
                } else {
                    cout << "You don't see that here." << endl;
                }
            }

        } else if (choice == MENU_MAP) {                      // map (always available)
            // The old simple map was removed; this is the detailed map only.
            showDetailedMap(roomName, itemLoc, grid, current, movesLeft,
                            countClues(clueFound, NUM_CLUES));

        } else if (choice == MENU_HELP) {                     // help
            cout << "Type the number of a menu option and press Enter." << endl;
            cout << "Option 0 exits the game from any menu." << endl;
            cout << "Goal: get the laptop, admin token, and firewall disk," << endl;
            cout << "then use the laptop in the Server Room before moves run out." << endl;
            cout << "Taking items scores points; saving moves gives a bonus." << endl;
            // NEW: the full instructions page, listing every menu button.
            showInstructions();

        } else if (choice == MENU_HINT) {                     // hint (changes with progress)
            // All hints print in magenta so they look different from story text.
            // The if / else-if chain checks what you already have, in the order
            // you need things, so the hint always points at your NEXT step.
            if (itemLoc[LAPTOP] != IN_INVENTORY)
                cout << MAGENTA << "Hint: you need the laptop from the Security Office." << RESET << endl;
            else if (itemLoc[TOKEN] != IN_INVENTORY && itemLoc[BADGE] != IN_INVENTORY)
                cout << MAGENTA << "Hint: find an access badge in the Archive (northwest corner)." << RESET << endl;
            else if (itemLoc[TOKEN] != IN_INVENTORY)
                cout << MAGENTA << "Hint: the token is in the Network Closet, east of the Server Room." << RESET << endl;
            else if (itemLoc[FIREWALL_DISK] != IN_INVENTORY && itemLoc[VAULT_KEY] != IN_INVENTORY)
                cout << MAGENTA << "Hint: the firewall disk is in the Vault (east side, south of the Network Closet)." << RESET << endl;
            else if (itemLoc[FIREWALL_DISK] != IN_INVENTORY && itemLoc[FLASHLIGHT] != IN_INVENTORY)
                cout << MAGENTA << "Hint: the Garage is dark. Get a flashlight from the Help Desk." << RESET << endl;
            else if (itemLoc[FIREWALL_DISK] != IN_INVENTORY)
                cout << MAGENTA << "Hint: the vault key is in the Parking Garage (west side, south of the Help Desk)." << RESET << endl;
            else
                cout << MAGENTA << "Hint: use the laptop in the Server Room." << RESET << endl;
            // NEW: a second hint line about the murder case.
            showMysteryHint(clueFound, caseSolved);

        } else if (choice == MENU_TALK) {                     // NEW: talk to a suspect
            int who = pickSuspect("TALK", suspectName);
            if (who == PICK_EXIT) {
                playing = false;
            } else if (who >= 0) {
                if (suspectRoom[who] != current) {
                    cout << suspectName[who] << " is not in this room." << endl;
                } else {
                    cout << CYAN << BOLD << suspectName[who] << " (" << suspectRole[who] << "):" << RESET << endl;
                    cout << CYAN << "  \"" << suspectTalk[who] << "\"" << RESET << endl;
                    // The first talk can give a clue (addClue ignores repeats).
                    if (suspectClue[who] != NO_CLUE)
                        addClue(clueFound, suspectClue[who], score, clueName);
                }
            }

        } else if (choice == MENU_NOTES) {                    // NEW: the case notebook
            showNotebook(clueName, clueText, clueFound, suspectName, suspectRole, suspectClue);

        } else if (choice == MENU_SEARCH) {                   // NEW: search the room
            if (current == GARAGE && !hasLight) {
                cout << "It's too dark to search." << endl;
            } else {
                movesLeft--;                                  // searching takes time
                int foundNow = 0;
                for (int c = 0; c < NUM_CLUES; c++)           // check every clue
                    if (clueRoom[c] == current && !clueFound[c]) {
                        cout << CYAN << clueText[c] << RESET << endl;
                        addClue(clueFound, c, score, clueName);
                        foundNow++;
                    }
                if (foundNow == 0)
                    cout << "You search the room carefully but find nothing new. (-1 move)" << endl;
            }

        } else if (choice == MENU_ACCUSE) {                   // NEW: accuse the killer
            int proof = countClues(clueFound, NUM_INCRIMINATING);
            if (caseSolved) {
                cout << "The case is already solved." << endl;
            } else if (proof < CLUES_NEEDED) {
                cout << RED << "Not enough evidence. You need " << CLUES_NEEDED
                     << " incriminating clues (you have " << proof << ")." << RESET << endl;
                cout << "Try Search (15), Talk (13), and Use (7) on the evidence." << endl;
            } else {
                int who = pickSuspect("ACCUSE", suspectName);
                if (who == PICK_EXIT) {
                    playing = false;
                } else if (who >= 0) {
                    if (who == KILLER) {
                        caseSolved = true;
                        score += 100;
                        showBanner("Case solved: " + suspectName[who], GREEN);
                        cout << GREEN << BOLD << SOLVED_ART << RESET << endl;
                        cout << "Marcus slipped a sedative into Hale's coffee. Hale had found the" << endl;
                        cout << "data theft and Marcus was the thief. +100 points." << endl;
                    } else {
                        movesLeft -= 5;                       // a wrong accusation wastes time
                        cout << RED << suspectName[who] << " has an alibi. The real killer slips away. -5 moves." << RESET << endl;
                    }
                }
            }
        }
    }

    // ---------- Ending ----------
    // The loop is over. Work out WHY: a win, running out of moves, or quitting.
    if (won) {
        cout << GREEN << BOLD << WIN_ART << RESET << endl;   // green = success
        int bonus = movesLeft * 2;                   // reward saving moves
        score += bonus;
        cout << "\nMoves left: " << movesLeft << " (bonus +" << bonus << ")" << endl;
        // Rank depends on how many moves were left (checked from best to worst).
        string rank = "Junior Analyst";
        if (movesLeft >= 20)      rank = "Elite Analyst";
        else if (movesLeft >= 10) rank = "Senior Analyst";
        cout << "Rank: " << YELLOW << BOLD << rank << RESET << endl;
    } else if (movesLeft <= 0 && playing) {
        cout << RED << BOLD << LOSE_ART << RESET << endl;    // red = game over
    }
    // NEW: the case report at the end of the game.
    cout << "\n" << BOLD << "--- CASE REPORT ---" << RESET << endl;
    cout << "Clues found: " << countClues(clueFound, NUM_CLUES) << "/" << NUM_CLUES << endl;
    cout << "Stolen data recovered: " << (dataRecovered ? "yes" : "no") << endl;
    if (caseSolved)
        cout << GREEN << "Murder case: SOLVED. Marcus Cole is in custody." << RESET << endl;
    else
        cout << YELLOW << "Murder case: UNSOLVED. The killer was Marcus Cole." << RESET << endl;
    string detective = "Rookie";
    if (caseSolved)                               detective = "Master Detective";
    else if (countClues(clueFound, NUM_CLUES) >= CLUES_NEEDED) detective = "Investigator";
    cout << "Detective rank: " << YELLOW << BOLD << detective << RESET << endl;
    cout << "Final score: " << BOLD << score << RESET << endl;
    cout << "Thanks for playing!" << endl;
    return 0;
}
