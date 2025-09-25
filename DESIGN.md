# CS50 Nuggets
## Design Spec

## Client Design

### User interface
The command-line should look like: ``./client hostname port [player name]``
where the hostname is the address of the server and the port number tells the server where to expect messages. 
The optional third parameter determines the mode of the game: player or spectator. If there is a third argument, this represents the player name and makes the user a player, otherwise the user is a spectator.

### Inputs and outputs
Inputs (keystrokes): 
All of the relevant keystrokes and their commands can be found in the requirements spec. 

The keystroke ‘Q’ allows any player or spectator to quit, while all other valid keystrokes determine a player’s movement throughout the grid.

Outputs (display):
The program displays the status and grid to the screen using ncurses. The descriptions of these outputs can be found in the requirements spec.

### Functional decomposition into modules
‘support’ library- `message.c` allows the messages to be sent back and forth between server and client and `log.c` is used to log the messages
‘nCurses’ library- allows the client to display and update information on the screen as well as accept keystrokes from the user

### Pseudocode for logic/algorithmic flow
```
parse command-line arguments
    log to stderr and exit non-zero if error
initialize ‘message’ module using message_init
    exit non-zero on error
set address using hostname and port
    log to stderr and exit non-zero on error
if ‘player name’ argument provided
    set player mode to true
    send ‘PLAY’ message with player name to server
else
    set player mode to false
    send ‘SPECTATE’ message to server
start a message loop 
    send ‘KEY’ message for each keystroke
    handle each kind of message using handle_message
    exit loop when QUIT message received
shut down modules
print QUIT message
```
#### main
```c
parse command-line arguments
initialize 'message' and 'log' modules
set address using hostname and port
initialize curses
if ‘player name’ argument provided
    set to player mode
    send ‘PLAY’ message with player name to server
else
    set to spectator mode
    send ‘SPECTATE’ message to server
create a message loop that handles input and received messages
shut down modules
print quit message
```
#### send_playMessage
```c
    check address
    use message_send to send “PLAY playername” to server
```
#### send_spectateMessage
```c
    check address
    use message_send to send “SPECTATE” to server
```
#### send_keyMessage
```c
    use message_send to send “KEY k” with given keystroke
```
#### handle_input
```c
    get the clientUser from argument
    get the pointer to server
    check if the server address is invalid
        return true if invalid
    get char from keystroke
        return true if EOF character
    send ‘KEY k’ message to server
    return false    
```
#### handle_message
```c
if message starts with ‘OK ‘
        handle_okMessage()
    else if message starts with ‘GRID ‘
        handle_gridMessage()
    else if message starts with ‘DISPLAY ‘
        handle_displayMessage()
    else if message starts with ‘GOLD ‘
        handle_goldMessage()
    else if message starts with ‘QUIT ‘
        handle_quitMessage()
        return true
    else if message starts with ‘ERROR ‘
        handle_errorMessage()
    else 
        handle_malformedMessage()
    refresh screen with updates
    return false
```
#### display_status
```c
    write status on top line 
    clear any other characters  
```
#### display_grid
```c
    print string below the status line
```

### Major data structures

The client program utilizes a `clientUser` struct to hold additional information to be accessed within the message loop in the handle_message functions. The values contained in this struct are explained in `IMPLEMENTATION.md`.


# Server Design

## The User Interface

The server operates without a direct user interface, running in a command-line environment and interacting with clients through network communications. It outputs a grid as an interactive interface for clients to move and collect gold, managing player movements and gold collection without direct UI interaction.

## Inputs and Outputs

### Inputs:

- **From the player**: Receives messages for joining, moving, and quitting the game.
  - Joining: `PLAY [real name]`
  - Moving: `KEY [k]` (k is a keystroke)
  - Quitting: `Q`
- **From the spectator**: Receives `SPECTATE` to establish as a spectator.

### Outputs:

- **To the player**: Outputs include messages for game full, empty player name, grid size, gold collection, current grid view, game termination, and player quitting.
- **To the spectator**: Messages for new spectator creation and spectator quitting.

## Functional Decomposition Into Modules

- `support` library for server/client functionality.
- `cs50lib` library for hashtable data structures.
- `map` module for map representation and player movement.

### Functional decomposition

Functions:
```
main: parses command line and initializes the game
play_game: starts the actual game and starts up server
game_over: handles when all gold is collected and game is over
handle_message: handles messages sent over from client
update_everyone: calls functions to update players and spectators about current game state
update_player: updates player about the current state of their game and if they collected gold on the previous action 
update_spectator: sends the spectator an updated version of the master map
handle_newPlayer: handles a new player joining a game, needs to check maximum player size and player name
handle_newSpectator: deals with a new spectator logging in, needs to kick and replace old one
handle_playerQuit: deals with a player quitting a game
handle_malformedMessage: deals with any incorrect messages

```

## Pseudocode for Server Logic

From REQUIREMENTS.md:
Pseudo code for entire module 
```
Execute from a command line per the requirement spec.
Create game module and assign initial values to its attributes
Parse the command line, validate parameters.
Call `play_game()` to initialize the message module and log
    Print the port number on which we wait.
    Call `message_loop()` to await clients and handle messages
Call `gameOver()` to inform all clients the game has ended.
Clean up.
```

### Functions

#### main
```
If 1 or 2 arguments have not been passed from command line:
  Print error to stderr.
  Exit.
If first argument (map file name) is null:
  Print error to stderr.
  Exit.
If optional seed int has been passed:
  Call srand() on the seed.
Else:
  Call srand(getpid()) to produce random behavior.
Open file from map file name.
  If file cannot be opened for reading:
    Print error to stderr.
    Exit.
Call `map_init` on file.
Initialize variables in game struct
Call `play_game` on the global game variable.
exit(0).
```

#### play_game
```
Call `message_init` to find port number.
Initialize the server’s log to be standard error.
Output the server’s port number.
Call `message_loop` to handle messages from clients.
Call `game_over()` to alert clients game is over.
Print out a tabular summary of the game's result and send to all remaining clients.
Call message_done().
```

#### game_over
```
For all players and spectator currently in the game:
Send a message to the players saying the game is over.
```

#### handle_message
```
If the amount of gold remaining is greater than 0
    If the message is of the form PLAY real name:
        Handle the new player.
        return the result of handle_newPlayer
    If the message is of the form SPECTATE:
        Handle the new spectator.
        return the result of handle_newSpectator
    If the key stroke is Q:
        Handle player quit.
        return the result of handle_playerQuit
    If the key stroke is another letter and the sender is not a spectator:
        Handle the player’s move.
        return the result of handle_playerMove
    If the message is not of any of the above formats and the sender is not a spectator:
        Handle malformed message
        return the result of handle_malformedMessage
    Else 
        return false
Else
    return true
```

#### update_everyone
```
create struct representing who (if anyone) collected gold and how much they collected
update all players of gold collection, movement, player addition/subtraction
update the spectator of gold collection, movement, player addition/subtraction
```

#### update_player 
```
if the player is active (ie has not quit)
    determine the amount of gold collected and who collect it 
    update the player's map
    send a message to the player about the gold collected and created
    send the player their updated map 
```

#### update_spectator
```
if there is a spectator 
    send them a message related to the remaining gold 
    send the spectator the updated master map 
```

#### handle_newPlayer
```
If the maximum number of players has not been met:
    Format the player's username 
    Determine their ID
    Add the player to the hashtable of players in the game.
    While the player’s window is not big enough:
        Send a message to the player telling them the number of rows and columns in the grid.
        Send a message to the player indicating that they are ok to join the game.
        Send a message to the player describing the size of the game and the player's current gold status.
Else:
    Send a message to the player indicating they cannot join the game.
Update everyone in the game on the current game status
```

#### handle_newSpectator
```
If there is not already a spectator:
  Add the client as the game's spectator.
  increment the number of spectators
Else:
  Send a message to the client that they are ok to join the game.
  Remove current spectator.
  Establish the client as a spectator.
  Send a message to the previous spectator that they are no longer in the game
return false
```

#### handle_playerMove
```
    
if the move is lowercase
    Move the client based on its keystroke using `map_playerMove`.
if it is upper case
    continue to the move the client in that direction until it no longer can
Update UI string representation of map.
Send the updated string representation of the map to the player.
Send a message to the client indicating current gold status.
Update everyone in the game on the current game status
Return if the message loop should terminate or not

```

#### handle_playerQuit
```
if a player wants to quit 
    find the player in the hashtable 
    set its status is inactive
    send a message to the player saying they quit 
    subtract one from the number of players 
    update everyone still in the game on the game's current status 
    return if the message loop should terminate or not
else if a spectator wants to quit 
    send a message saying thanks for watching 
    set the number of spectators to 0
    return false
```

#### handle_malformedMessage
```
Send a message to the client who sent the malformed message that that message can not be processed 
update everyone on the game's current status
return false
```

## Major Data Structures

- **Hashtable**: Maps string representations of addresses to player
- **Game struct**: Holds game state, and all relevant information about the game.
    struct def game     
-**Spectator Struct**: Holds the address of a spectator if there is one
-**playerGoldCollected struct**: Upon some sort of action in the game, stores the player (if any) who just collected gold and how much gold they collected
    

## Map module

### Functional decomposition

Functions:
```
map_initialize: initializes the map from a file
map_getNumRows: returns the number of rows in a map.
map_getNumCols: returns the number of columns in a map
map_delete: delete's the map and frees all allocated memory
map_print: prints out a map to a 2D Array from a 2D Square Grid
map_getType: returns the type at a specific x,y coord on the map
map_getGoldAtCoord(map_t* map, int x, int y): randomly generates a value to determine how much gold is at a spot when it's picked up
map_validateMove: make sure a player's move based on the recieved key is a valid move within the map
map_distributeGold: function to distribute gold throughout a map
isRoomSpot: check whether spot is of room type
isGridPoint: check whether or not a point is on the intersection of two squares
map_isSpotVisible: check wether a spot is visible on a map based on x, y coords
map_initPlayerView: drops a player on a map and initializes their player view
map_playerMove: based on an input key and a player physically makes the player move
map_updatePlayerView: calculates a current players visibility based on their surroundings and updates their playerMap
map_copy: creates a deep copy of the map
map_delete: frees all memory associated with a map struct, to be called at the end of the game
```


### Pseudo code for logic/algorithmic flow


#### map_intialize

```
Set the number of columns to the length of the first line
Set the number of rows to the number of lines in the file
for loop through the number of rows
    read in line of file
    for loop through number of cols
        grid[i][j] = new Square Struct with type (line[j]) and 0 gold
```

#### map_print

```
Initialize a new character 2D array called tempGrid
loops through rows
    Loops through cols
        Retrieve the type of the square at grid[i][j]
        Set tempGrid[i][j] to the retrieved type
return the tempGrid 2D Array
```

#### map_turnIntoString

```
Allocate a string the length of rows * cols
Store result of map_print in a char** called temp
    Loop through rows
        Loop through cols
            char* tempChar = the value of the grid at [i][j]
            String concatenate tempChar to temp
Return temp
```


#### map_getType

```
Set a variable of char type to grid[i][j] -> type
Return the variable that represents the type we just retrieved
```

#### map_validateMove

```
Check whether key is valid after uncapitalizing it
Set a temp coordinate equal to the result of the move
Check whether the temp coord is valid, if the move is l, check whether              
           grid[x+1][y] is valid (if it is an empty space)
Return true or false based on whether move is valid or not
```


#### map_playerMove

```
Check whether move is valid
If gold has been picked up
    Calculate how much gold is in that square based on a number between 1 and goldRemaining-pilesRemaining
    Subtract the random amount of gold from gold remaining
    Subtract one from piles remaining
Else
    Change the coordinates of the player to that new space
    Change the master to represent this move
``` 


#### map_distributeGold

```
Pick a random number in between min and max gold piles and set that to totalGoldPiles
Set goldPilesLeft to totalGoldPiles


While goldPilesLeft>0
    For the number of rows
        For the number of columns
            If the square’s type at [i][j] is ‘.’
                Divide the number of piles by Row*Columns to find a      
                    percentage chance whether a gold pile gets dropped
```

### bool isRoomSpot(map_t* map, int x, int y);
```
    If coordinates are outside the bounds of the map
        return false
    Else
        If grid spot at x,y is of type ".", "*", "|", "-", or a letter
            return true
        Else 
            return false
```

### bool isGridPoint(float checkX, float checkY);
```
    If x is an integer and y is an integer
        return true
    Else
        return false
```

bool map_isSpotVisible(map_t* map, player_t* player, int x, int y);
```
    Assign values to local variables
    If line is vertical
        Assign correct values to x_naught,x_f, y_naught, and y_f 
    Else if line is horizontal
        Assign correct values to x_naught,x_f, y_naught, and y_f
    Else
        Assign correct values to x_naught,x_f, y_naught, and y_f
    Iterate through x values
        If line is horizontal
            newY = py
        Else
            newY defined by line with calculated slope
        If gridpoint 
            If not room spot
                return false
        Else
            if roomspot is on neither side of intersecting line
                return false
    Iterate through y values
        If line is vertical
            newX = px
        Else
            newX defined by line with calculated slope
        If gridpoint 
            If not room spot
                return false
        Else
            if roomspot is on neither side of intersecting line
                return false
    return true
```

#### map_initPlayerView
```
Loop through rows
    Loop through columns
        If map_isSpotVisible
            Change the [i][j] of the player’s currentVisibility to the [i][j]  
                    of master grid and set the spot to a known spot
```

#### map_updatePlayerView
```
Reset all visibility to zero
Loop through num rows
    Loop through num cols
        Recalculate visibility for each square


Set all previously known spots but not currently visible to blank spots or walls, no gold or player’s should be visible then
```

#### map_copy
```
Make a deep copy of the map
Set rows and columns of new map equal to old map
Loop through and set the squares on the old map equal to squares on new map
```

#### map_delete
```
Free all memory associated with map
Loop through and free each array of grids
Free the overall grid
Free the overall map
```

### Major data structures

Square Struct:
    char type;
    int visibility;
    int known;

Square Types:
    ‘ ‘ = solid rock, cannot move into this space ever
    ‘.‘ = empty spot in room


