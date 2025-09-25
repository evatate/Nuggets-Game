# CS50 Nuggets
## Implementation Spec
### Fall 2024

According to the [Requirements Spec](REQUIREMENTS.md), the Nuggets game requires two standalone programs: a client and a server.
Our design also includes player and map modules.
We describe each program and module separately.
We do not describe the `support` library nor the modules that enable features that go beyond the spec.
We avoid repeating information that is provided in the requirements spec.

## Plan for division of labor

Our distribution as labor was broken down as follows, Cathy and Eva work on the client and server. Max works on the player module and visibilit and Eva works on the map module and all the player movement involved.

### Data structures

    Individual data structures are detailed as nececassary for each module

# Client

## Data Structures
The client utilizes `struct clientUser` to hold important information to be used in the message loop. It contains a pointer to the address of the server so that the client can send keystroke messages within the message loop. It has a bool `isPlayer` to identify the user as a spectator or player and a `char letter` to hold the character key for the player. The `status` character array is used to store and modify the current status of the user. `errorReceived` identifies if the user received an ERROR message from the server so it can update the status accordingly. `quitMessage` stores the message sent by the server for access after the user exits the message loop upon quitting. 

## Definition of Function Prototypes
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

## Detailed pseudocode
```c
int main (const int argc, char* argv[]);
parse command-line arguments
        log to stderr and exit non-zero if error
    initialize ‘message’ module using message_init
        exit non-zero on error
    set address using hostname and port
        log to stderr and exit non-zero on error
    initialize log module to stderr
initialize curses
make a new clientUser to represent the user
    exit if memory allocation fails
    if ‘player name’ argument provided
        set isPlayer to true
        send ‘PLAY’ message with player name to server
        handle ‘QUIT’ message if received 
    else
        set isPlayer to false
send ‘SPECTATE’ message to server
    start a message loop 
    shut down message/log modules and free memory
    print quit message
```
```c
static void initialize_curses()
initialize screen
set to accept keystrokes immediately
set to not print characters to screen
```
```c
void send_playMessage(addr_t server, char* playername)
    check address
    use message_send to send “PLAY playername” to server
```c
```c
void send_spectateMessage(addr_t server)
    check address
    use message_send to send “SPECTATE” to server
```
```c
void send_keyMessage(addr_t server, char k)
    use message_send to send “KEY k” with given keystroke
```
```c
static bool handle_input(void* arg)
    get the clientUser from argument
    get the pointer to server
    check if the server address is invalid
        return true if invalid
    get char from keystroke
        return true if EOF character
    send ‘KEY k’ message to server
    return false    
```
```c
static bool handle_message(void* arg, const addr_t, const char* message);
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
```c
static char handle_okMessage(const char* message, struct clientUser* user)
    get player character from message and update in user struct
```
```c
static void handle_gridMessage(const char* message);
    scan message to get nrows and ncols
    get the dimensions of the window using ncurses
    while window size is less than nrows + 1 x ncols + 1
        prompt message to enlarge window size on top line
        get dimensions of window
    clear the screen
```
```c
static void handle_goldMessage(const char* message, struct clientUser* user)
    scan message to get n, p, and r
    if the user is a spectator
        update user status with a spectator message
    else 
        update user status with a player message
    if the player collected gold
        add a ‘GOLD received’ message to status
    if a player typed an invalid key
        add an ‘unknown keystroke’ message to status
    display the status
```
```c
static void handle_displayMessage(const char* message)
    get map string from message
    display string
```
```c
static void handle_quitMessage(const char* message, struct clientUser* user)
    turn off curses
    store message in user struct
```
```c
static void handle_errorMessage(const char* message, struct clientUser* user)
    do nothing if user is spectator
    update user to identify an error was received
```
```c
static void handle_malformedMessage(const char* message)
    log message
```
```c
static void display_status(char* status)
    write status on top line 
clear any other characters  
```
```c
static void display_grid(const char* grid)
    print string below the status line
```

## testing
### unit testing
We can run client with improper command-line parameters and then with both cases of two and three parameters. We can try to run client with an invalid server. We will test the individual handle-message and send-message functions using ‘miniserver.c’ by sending the expected message types as well as malformatted messages.

### integration testing
We can run the client with the shared server in cs50-dev to see that it works properly with a functional server. Play the game as a player and a spectator. Try multiple spectators. 

### system testing
Once everything else works, we can run the client with the completed server. All four of us will play the game on the same server.

# Server 

## Data Structures 

-**Hashtable**: Maps addresses to player or spectator structs.

-**spectator struct**: holds address of spectator (if there is one)
``` 
struct spectator 
    addr_t address; 
```

-**game struct**: Holds game state
```
struct def game     
    int goldRemaining; 
    int pilesRemaining; 
    map_t* masterMap; 
    hashtable_t* players; 
    player_t** playerOrder;
    struct spectator spectator; 
    int numPlayers; 
    int numSpectators;
    int nRows; 
    int nCols;  
```

-**playerGoldCollected struct**: to help update game state
stores who (if anyone) just collected gold 
and how much gold it was
``` 
struct playerGoldCollected 
    addr_t collector; 
    int goldCollected; 
```
## Definition of Function Prototypes 

```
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
    

## detailed pseudocode
```
int main (const int argc, char* argv[]);
    If argc not equal to 2 or argc not equal to 3
        Print invalid number of arguments to stderr
        Exit non-zero
    Assign the first argument as the map file name (allocate memory)
    Open the file for reading 
    If the file is null
        Print unable to open map file to stderr
        free memory allocated to filename
    free memory allocated to map filename
        Exit non-zero
    If there are 3 arguments
        If the third argument is a valid integer 
            Generate random numbers using that integer as a seed using srand()
        Else 
            Generate random number using srand(getpid())
    else
        Generate random numbers using srand(getpid())

    Call map_initialize on file
    store the number of goldpiles generated by map_distributeGold in variable
    Initialize game struct’s variables
    Call play_game on global game
Clean up
    exit(0)
```

```
int play_game();
Initialize server’s log to be recorded in stdout 
Call message_init to get port number
Print server’s number to stdout
Message_loop (expects messages from clients)
When the message loop terminates:
Call game_over() to tell all clients the results of the game
Call log_done to stop logging
Call message_done to terminate the server
Return 0 if all processes are successful
```

```
bool handle_message(void* arg, const addr_t from, const char* message);
    If gold remaining is greater than 0
    Else If message from client starts with SPECTATE
        return handle_newSpectator
    Else If message from client starts with PLAY
        return handle_newPlayer
    
    Else If keystroke == Q:
        return handle_playerQuit
    Else If message starts with KEY and keystroke == valid move
        return handle_playerMove
    Else
        Call handle_malformedMessage 
        return false
 
    return true
```

```
bool update_everyone(const addr_t from, int amtGold);
    Create a playerGoldCollected struct 
    Assign values to player's collector and goldCollected attributes
    
call hashtable_iterate to update all players 
call update_spectator

If there is no gold remaining
    return true
return false

```

```
void update_player(void* arg, const char* key, void* item);
    Create new playerGoldCollected struct to see who has collected gold
    Access members of struct created
    Create a new player
    If player is active
        Initialize player's view
        Set variable for the amount of gold collected to zero
        If player has collected gold             Assign value to variable
        Find size of output message
        Allocate memory and create gold message
        Send message
        Use getPlayerMap function to change player's map to new view
        Turn map into string
        Display map
        Clean up allocated memory
        
```

```
void update_spectator();
    If the number of spectators in the master game is one
        Create gold message
        Call message_send to send the spectator a message about how much gold is left in the game 
        Free up message memory
        Call message_send to send the spectator a string representation of the current master map
        Clean up allocated memory

```
```
bool handle_newPlayer (void* arg, const addr_t from, const char* message);
    assign address value to constant variable
    If number of players < max_players
        If player is not already playing
            Allocate memory for attributes 
            Process playerName
            Free memory allocated to messageCopy
            If playerName is valid
                Create player
                Add player to hashtable of players
                Send message to player with num_rows and num_columns in grid
                Free memory allocated for message
                Send message to player saying they can join game
                Free memory allocated for message
                return terminate
            Else
                Send message indicating name is invalid
                return false
        Else
            Send message indicating client is already playing
    Else
        Send message saying game is already full
        return false
            
```

```
bool handle_newSpectator (void* arg, const addr_t from, const char* message);
If spectator hashtable doesn’t exist
                Create hashtable and add client to table
        Else:
                Remove current spectator from hashtable
                Send message to client saying they can join the game
                Add client to spectator hashtable 
```

```
bool handle_playerMove(void* arg, const addr_t from, const char* message);
    Find player who wants to move
    If there is nothing after KEY, send message indicating invalid move request
    Free memory allocated for message
    While map_validateMove()
        Call and assign map_playerMove (Move client appropriately given keystroke)
        Add collected gold to total
    Update everyone with status of collected gold
```

```
bool handle_playerQuit (void* arg, const addr_t from, const char* message);
    Find player using address
    Send message to client indicating they quit game (one for client, and one for spectator)
    
    Set player active attribute to false
    return false
```

```
bool handle_malformedMessage(void* arg, const addr_t from, const char* message);
    Send message to client that message cannot be processed (give usage if needed)
    set collected gold to zero
    return false
```

``` 
void send_gameOverMessage (void* arg, const char* key, void* item);
    Send a message to player saying the game is over
```

```
void game_over();
    Create game over message
    add all players' summaries to message
    Send message to all players 
    If spectator exists
        Send message to spectator
    Free memory allocated to message
```
## testing plan
### unit testing
    We can test each function by manually giving them messages/keystrokes (imitating the client) we can just print out the results to check if program acts appropriately. For example, we can see if an error is thrown if we give an invalid message or keystroke. We can also see if players have been properly added/removed from the game by checking the hashtable.
### integration testing
    Once the map and client are up and running, we will modularly test each function in logical game order to see whether each thing is working. We will start by initializing a new map from a text file and displaying that. Once we know that is working, we can attempt to distribute gold, and eventually work up to moving a singular player across the map who can collect gold. We have identified the visibility to cause us the most difficulty so we prioritize that last and make everything visible for the player in initial stages of testing.

    
### system testing
Once everything is finished, we fire up both a client and server, and for even more rigorous testing initialize multiple clients using different computers or tmux to split a terminal. Here by moving a player around, and picking up every gold pile, moving through passages, attempting erroneous movements, and walking into other players, we can test every game mechanic. Once all the gold has been collected, the tallies will be scored up and displayed and this can be cross referenced with players to make sure the leaderboard is working.

---

## Limitations

This section may not be relevant when you first write your Implementation Plan, but could be relevant after completing the implementation.



## Map Module

### Data structures


#### Map Struct:
    Square** grid;
    int numRows;
    int numCols;
    map_t* originalMap;
#### Square Struct:
    Char type; (any of the types mentioned in design)
    int visibility (0 for invisible, 1 for visible)
    int known (0 for not known, 1 for known)


### Definition of function prototypes
    map_t *map_initialize(FILE *fp);
    int map_distributeGold(map_t *map, int minGoldPiles, int maxGoldPiles, int maxGold);
    int map_getGoldAtCoord(map_t *map, int goldRemaining, int goldPilesRemaining);
    void map_print(map_t *map);
    char **map_save(map_t *map);
    char *map_turnIntoString(map_t *map);
    int map_getNumRows(map_t *map);
    int map_getNumCols(map_t *map);
    char map_getType(map_t *map, int x, int y);
    bool map_validateMove(map_t *map, player_t *player, char key);
    map_t *map_initPlayerView(map_t *map, player_t *player);
    bool map_isSpotVisible(map_t *map, player_t *player, int x, int y);
    void map_updatePlayerView(map_t *map, player_t *player);
    int map_playerMove(map_t *map, player_t *player, char key, int goldRemaining, int pilesRemaining, player_t **playerArray);
    void map_delete(map_t *map);
    map_t *map_copy(map_t *map);
    void map_playerQuit(map_t *map, player_t *player);
    int map_capitalLetterPlayerMove(map_t *map, player_t *player, char key, int goldRemaining, int pilesRemaining, player_t **playerArray);
    map_t *map_getOriginalMap(map_t *map);
    void map_free2DArray(map_t *map, char **characterMap);

### Detailed pseudo code

map_t* map_initialize(FILE* fp);
```
Initialise a new map struct
While a temp string line = file_readLine(fp) and is not null
    Increment map->numRows by 1
    For loop through the length of line using strlen
        If map->numRows == 1
            Increment map->numCols by 1
        Initialise a new square struct
            Set the type of square to the character being read in
            Set the visibility to 1 since the master map can see everything
        Set map->grid[i][j] to the new square struct
```


int map_getNumRows(map_t* map);
```
Return map->numRows
```

int map_getNumCols(map_t* map);
```
Return map->numCols
```

void map_delete(map_t* map);
```
Loop through map_getNumRows
    Loop through map_getNumCols
        Free every square struct
Free the map struct itself
```

bool isRoomSpot(map_t* map, int x, int y);
```
    If coordinates are outside the bounds of the map
        return false
    Else
        If grid spot at x,y is of type ".", "*", "|", "-", or a letter
            return true
        Else 
            return false
```

bool isGridPoint(float checkX, float checkY);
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

void map_print(map_t* map);
```
Create a temp 2D character array and malloc it to be the size numRows * numCols
Loop through map_getNumRows
    Loop through map_getNumCols
        For each square, set the char array temp[i][j] to square->type
    Free the array
Free the overall 2D array
```


char map_getType(map_t* map, int x, int y);
```
Return map->grid[x][y]->type
```
int map_getGoldAtCoord(map_t* map, int goldRemaining, int goldPilesLeft);
```
If (goldPilesLeft is greater than 1)
Calculate how much gold is in that square based on a 
number between 1 and goldRemaining-pilesRemaining, 
find a random number between these values
Return that random value
Else
    Return goldRemaining since all the gold left needs to be distributed
```


bool map_validateMove(map_t* map, player_t* player, char key);
```
Check whether key is valid after uncapitalizing it


Set a temp coordinate equal to the result of the move, if the key is an l, check whether grid[x+1}{y} is valid (if it is an empty space)


Check whether the temp coord is valid, make sure it doesn’t equal a wall or an empty space, the move is still okay if there is gold on the adjacent square or another player


```
int map_distributeGold(map_t* map, int minGoldPiles, 
                 int maxGoldPiles, int maxGold);
```
Pick a random number in between min and max gold piles and set that to totalGoldPiles
Set goldPilesLeft to totalGoldPiles


While goldPilesLeft>0
    For loop through map->numRows
        For loop through map->numCols
            If the square’s type at map->grid[i][j] is ‘.’, a blank space
                Divide the number of piles by Row*Columns to find a      
                    percentage chance whether a gold pile gets dropped
                Get a random number, and if it is below the percentage 
            threshold
                Change the square’s type at map->grid[i][j] to ‘*’


Return the amount of gold piles distributed
```


bool map_isSpotVisible(map_t* map, player_t* player, int x, int y);
```
set variables canSeeX and canSeeY to false
calculate slope and y intercept for line between player and spot
For cols in [playerX,spotX)
   calculate y coordinate using line
   check if y coordinate is within scope (between player and spot)
   check if y coordinate falls at the intersection between squares (is integer)
       canSeeX == true
   else
       if squares above and below y coordinate are room squares
           canSeeX == true


For rows in [playerY,spotY)
   calculate x coordinate using line
   check if x coordinate is within scope (between player and spot)
   check if x coordinate falls at the intersection between squares (is integer)
       canSeeY == true
   else
       if squares left and right of x coordinate are room squares
           canSeeY == true


if canSeeX and canSeeY are both true (no obstructions in x or y direction)
   return true  


```


map_t* map_initPlayerView (map_t* map, player_t* player);
```
Set the playerMap to the master map;
For loop through rows
    For loop through cols
        Calculate visibility for player for each square
        If (visibile)
            Set that spot to known and visible
```

char** map_updatePlayerView(map_t* map, player_t* player);
```
Loop through map->rows
    Loop through map->cols
        Reset all visibility to zero
        Keep known spots as known in the player map
Loop through map->rows
    Loop through map->cols
        If players previouslyVisible[i][j]->type is gold/player, change it to ‘.’


Loop through map->rows
    Loop through map->cols
      If current and previous visibility are not equal, and current visibility is 1
            previouslyVisible type changes to currentlyVisible type at coord
            previouslyVisible[i][j]->visibility changes to 1


Return map_print(previouslyVisible)     
```


int map_playerMove(map_t* map, player_t* player, char key, int goldRemaining, int pilesRemaining);
```
If a move is a valid move
    Set temp coordinates according to where the move would place the character
    Set their old spot to a blank space
    Save the player’s old coordinates
    Set their new coords according to their move
    If they have stepped over gold
        Increment their gold count using the result of getColdAtCord
    If they have stepped over another player
        Swap the locations of these two players on the master map
        Reflect the changes of each player’s new coords in their struct
    Else
        Move them and don’t change anything if they’re moving to a blank space
Update the player’s view
If another player was switched with, update their player view as well
```



int map_initPlayerView(map_t* map, player_t* player);
```
Loop through maps rows
    Loop through map’s columns
        Calculate a random chance to drop a player on an empty spot
        If that random threshold is reached
            Place the player at this spot
Use map_copy to create a copy of the current state of the game


Loop through map->numRows
    Loop through map->numCols
        Check using map function if map_isSpotVisible
            Update player’s currentVisibility  type to the correct type
            Update player’s currentVisibility[i][j] to 1 visibility
```

char* map_turnIntoString(map_t* map);
```
Call map_print and store it’s return value in a 2D character array called 2DMap, no need to allocate here
Allocate mapString, a string that’s sizeof(char)(numRows*numCols)+sizeof(char)numRows


Int tempIndex = 0;
Loop through map->numRows
    Loop through map->numCols
        mapString[tempIndex] = map->grid[i][j]->type to get it’s type at a coord
        Increment tempIndex by 1


Free the 2D map so it’s no longer useful to us
Return mapString
```


char** map_save(map_t* map);
```
Allocates a 2D character array based on rows and columns
For loop through num rows
    For loop through num cols
        If the Square is known
            Print out it’s actual type
        Else
            Print out a blank space because this spot is not known
    Add a null terminator to the end of the char*
```

void map_delete(map_t* map)
```
Loop through the number of rows in the map
    Free each row of Squares which is in the form of a Square array
Free the whole grid
Free the map
```

void map_playerQuit(map_t* map, player_t* player)
```
Identify X and Y coords of a player
Set the spot of the player to a blank space
```

int map_capitalLetterPlayerMove(map_t* map, player_t* player, char key, int goldRemaining, int pilesRemaining);
```
Run a while loop that keeps on moving a player along the specified key until invalid
    Call player_move with the lowercase key and keep track of gold collected
Return the amount of gold collected
```

map_t* map_copy(map_t* map)
```
Allocate a space for a full new map
Set rows and cols to the rows and cols of the passed in map
For the number of rows
Allocate an array of Squares, and set that array to passed in map array
Loop through number of columns
    Set each square to the respective square

Return the new map

```

## Testing plan


### unit testing


Even before the server is fully functional, we will test on sample inputs and print results out to a separate file or standard out and view the results. For example, once we get map_distributeGold working, we will feed in a sample initialised map, and print out the results of gold distribution to an external test text file to determine whether gold was distributed evenly and randomly. 


### integration testing


Once the server and client are up and running, we will modularly test each function in logical game order to see whether each thing is working. We will start by initialising a new map from a text file and displaying that. Once we know that is working, we can attempt to distribute gold, and eventually work up to moving a singular player across the map who can collect gold. We have identified the visibility to cause us the most difficulty so we prioritise that last and make everything visible for the player in initial stages of testing. A file called testMap.c was created for this purpose where new players were added to a map, moved around, collided, gold collected and results of each move were printed to check whether everything was running correctly and as intended.




### system testing


Once everything is finished, we fire up both a client and server, and for even more rigorous testing initialise multiple clients using different computers or tmux to split a terminal. Here by moving a player around, and picking up every gold pile, moving through passages, attempting erroneous movements, and walking into other players, we can test every game mechanic. Once all the gold has been collected, the tallies will be scored up and displayed and this can be cross referenced with players to make sure the leaderboard is working.


---


## Limitations


Sometimes small.txt doesn’t load or initialise correctly, but other times small.txt loads and functions completely normally, we are currently unsure of why this is.


# Player Module
## Data Structures
```
Player Struct:
addr_t* address;
        char playerID;
        char* playerUsername;
        int goldFound;
        int xCoord;
        int yCoord;
        map_t* playerGrid;
            bool isActive
```
## Definition of Function Prototypes
## Detailed Pseudocode
Define player struct with the attributes listed above

```
player_t* newPlayer(addr_t* address, char playerID, char* playerUsername, int xCoord, int yCoord, map_t* masterMap) 
    Create player using player struct
    If player == NULL 
        Print error to stderr
        Exit non-zero
    Initialise attribute values
    Return player
```

```
void playerDelete(player_t* player)
    Free player address
    Free player username
    Free player grid
```

```
addr_t* getAddress(player_t* player) {
    return player->address;
}
```

```
char getPlayerID(player_t* player) {
    return player->playerID;
}
```

```
char* getPlayerUsername(player_t* player) {
    return player->playerUsername;
}
```

```
int getGoldFound(player_t* player) {
    return player->goldFound;
}
```

```
int getXCoord(player_t* player) {
    return player->xCoord;
}
```

```
int getYCoord(player_t* player) {
    return player->yCoord;
}
```

```
map_t* getMap(player_t* player) {
    return player->playerGrid;
}
```

```
void setGoldFound(player_t* player, int goldFound) {
    player->goldFound = goldFound;
}
```

```
void setXCoord(player_t* player, int xCoord) {
    player->xCoord = xCoord;
}
```

```
void setYCoord(player_t* player, int yCoord) {
    player->yCoord = yCoord;
}
```

```
void displayPlayer(player_t* player) {
    printf("%c       %d %s\n", getPlayerID(player), getGoldFound(player), getPlayerUsername(player));
}
```
## Testing Plan
## Unit Testing
Can write a main function in the bottom of the player module to test the functionality of my getters and setters and ensure that attributes are being stored correctly. I can create a new player as an example, give an address, username and coordinates, and adjust them and then remove the player. I can also display the player info to make sure the formatting is correct. 
## Integration Testing
Once the server and client are up and running, we will modularly test each function in logical game order to see whether each thing is working. We will start by initialising a new map from a text file and displaying that. Once we know that is working, we can attempt to distribute gold, and eventually work up to moving a singular player across the map who can collect gold. We have identified the visibility to cause us the most difficulty so we prioritise that last and make everything visible for the player in initial stages of testing.

## System Testing
Once everything is finished, we fire up both a client and server, and for even more rigorous testing initialise multiple clients using different computers or tmux to split a terminal. Here by moving a player around, and picking up every gold pile, moving through passages, attempting erroneous movements, and walking into other players, we can test every game mechanic. Once all the gold has been collected, the tallies will be scored up and displayed and this can be cross referenced with players to make sure the leaderboard is working.

## Limitations
This section may not be relevant when you first write your Implementation Plan, but could be relevant after completing the implementation.




