# Nuggets

This repository contains the code for the CS50 "Nuggets" game, in which players explore a set of rooms and passageways in search of gold nuggets.
The rooms and passages are defined by a *map* loaded by the server at the start of the game.
The gold nuggets are randomly distributed in *piles* within the rooms.
Up to 26 players, and one spectator, may play a given game.
Each player is randomly dropped into a room when joining the game.
Players move about, collecting nuggets when they move onto a pile.
When all gold nuggets are collected, the game ends and a summary is printed.

## Materials provided

See the [support library](support/README.md) for some useful modules.

See the [maps](maps/README.md) for some draft maps.

## Other information
Our group completed two of the extra credit assignments: scrum and player visibility constrained to a circle.

## server 

A `server` allows clients to join a nuggets game as either a spectator or a player and handles player movement, player quit, and processes malformed messages. It also keeps track of the current state of the game and relays that information to its clients. It terminates the game when there is no gold remaining. 

### Usage 

A `server` accepts one or two command line arguments, a map file containing the ASII representation of the game map and an optional seed integer for randomization

     ./server map.txt [66] 

```c
int main (const int argc, char* argv[]);
int play_game();
bool handle_message(void* arg, const addr_t from, const char* message);
bool update_everyone(const addr_t from, int amtGold);
void update_player(void* arg, const char* key, void* item);
void update_spectator();
bool handle_newPlayer (void* arg, const addr_t from, const char* message);
bool handle_newSpectator (void* arg, const addr_t from, const char* message);
bool handle_playerQuit (void* arg, const addr_t from, const char* message);
bool handle_playerMove(void* arg, const addr_t from, const char* message);
bool handle_malformedMessage(void* arg, const addr_t from, const char* message);
void send_gameOverMessage (void* arg, const char* key, void* item);
void game_over();
```

### Implementation 

The user passes the two command line arguments to querier


In `main` the server parses the command line arguments and initializes the values of its internal game struct. It then calls `play_game` which sets up client server protocol. From there, the messages from the clients are handled in `handle_message` and passed to the appropriate helper functions based on the current state of the game. The functions also frequently call `update_everyone` to update all client on the current state of the game. When the gold has all been collected, the message loop is terminated and `main` calls game over which alerts all clients that the game has ended and tells them the final state of the game. Finally, main cleans up memory.

### Limitations
none have been identified 

### Files 
`server.c` - the implementation
`Makefile` - compilation procedure

### Compilation 
to compile, enter `make`

### Testing 
We have robustly tested server on both valid and erraneous cases to ensure that it works as described. Furthermore, we have run valgrind on valid and erraneaous cases to ensure that no memory leaks occur. 


## client 

A `client` can join a nuggets game, move around, collect gold, and quit. 

### Usage 

A `client` accepts two or three. A network, a port, and optionally a player name. If a playername is not entered, the client joins as a spectator 

    ./client plank 47657 [miranda]

```c
int main (const int argc, char* argv[]);
static void initialize_curses();
void send_playMessage(addr_t server, char* playername);
void send_spectateMessage(addr_t server);
void send_keyMessage(addr_t server, char k);
bool handle_input(void* arg);
bool handle_message(void* arg, const addr_t from, const char* message);
static void handle_okMessage(const char* message, struct clientUser* user);
static void handle_gridMessage(const char* message);
static void handle_goldMessage(const char* message, struct clientUser* user);
static void handle_displayMessage(const char* message);
static void handle_quitMessage(const char* message, struct clientUser* user);
static void handle_errorMessage(const char* message, struct clientUser* user);
static void handle_malformedMessage(const char* message);
static void display_status(char* status);
static void display_grid(const char* grid);
```

### Implementation 

The `client` joins the server on a network at the given point. From there the `client` can receive and interpret messages from the `server` and send messages to the `server`. When the user quits or the game is completed (all the gold is collected), the client exits the game and prints a message.


### Files 
`server.c` - the implementation
`Makefile` - compilation procedure

### Compilation 
to compile, enter `make`

### Testing 

We have robustly tested client on both valid and erraneous cases to ensure that it works as described. We have encountered no memory issues from the client other than expected still reachable memory as a result of our use of `ncurses`.

### Map Module

To compile the map module, simply run `make` in the top level directory of nuggets. Call `make clean` to remove any executable files associated with the map module. The map module holds code to deal with the actual creation of the grid the player plays on, and all the movement associated with it. Look in the `mapTesting` directory for code on how the map module was tested, and the file `aaravTestMap.c` the latest c file for this testing. In that directory, use `make` to compile, and `make acvalgrind` to test and check valgrind for memory errors.

### Files 
`map.c` - the implementation
`map.h` - the design
`Makefile` - compilation procedure

### Limitations
Sometimes corners and passageways (while not already in the passseway) are not visbile in the player view

**see design and implementation for more details**

## Player Module

The player module holds all information unique to a player. This module allows other parts of our code to access the player attributes through a series of getters and setters. For moving the player, please see the `map.c` module, and see`server.c` to see its implementation in the game. The player module was tested along with the map module in the `mapTesting` directory. In that directory, use `make` to compile, and `make valgrind` to test and check valgrind for memory errors.

### Files 
`player.c` - the implementation
`player.h` - the design
`Makefile` - compilation procedure

