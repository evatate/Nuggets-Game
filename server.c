/* 
 * server.c CS50 module 
 *
 * November 2024 
 * 
*/

#include <stdio.h>
#include <ncurses.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include "support/message.h"
#include "support/log.h"
#include "libcs50/hashtable.h"
#include "map.h"
#include "libcs50/mem.h"
#include "libcs50/file.h"
#include "player.h"


/* ***************** function prototypes **************** */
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
/* ***************** local data types **************** */
struct spectator {
    addr_t address; 
} ; 

struct game {
    int goldRemaining; 
    int pilesRemaining; 
    map_t* masterMap; 
    hashtable_t* players; 
    player_t** playerOrder;
    struct spectator spectator; 
    int numPlayers; 
    int ogNumPlayers;
    int numSpectators;
    int nRows; 
    int nCols;  
} ;

struct playerGoldCollected {
    addr_t collector; 
    int goldCollected; 
} ;

/* ***************** global variables **************** */
//global game variable
struct game master = {0}; 

//constants
int maxNameLength = 50; // max number of chars in playerName
int maxPlayers = 26;    // maximum number of players
int goldTotal = 250;    // amount of gold in the game
int goldMinNumPiles = 10; // minimum number of gold piles
int goldMaxNumPiles = 30; // maximum number of gold piles

/* ***************** main **************** */
/* Caller provides: map file name and optional randomization seed
 * We: parse the arguments, initialize a map for the game
 * initialize variables in the game struct, call playgame 
 * exit 1 if invalid number of command-line arguments or null argument
 * exit 2 if map file can not be opened for reading 
 * We assume: if the map file can be opened, it is a valid map 
 * 
*/
int 
main (const int argc, char* argv[]) {

    //verify there are one or two command line arguments 
    if (!(argc == 2 || argc == 3)) {
        fprintf(stderr, "Error: invalid number of command line arguments passed");
        return 1;
    }

    //open the map file for reading
    char* mapFileName = mem_assert(malloc(strlen(argv[1])+1) , "Erorr unable to allocate memory for file name");
    strcpy(mapFileName, argv[1]);
    FILE * mapFile = fopen(mapFileName, "r");

    //if file can not be read, print to stderr and exit
    if (mapFile == NULL) {
        fprintf(stderr, "Error: unable to open map file\n");
        mem_free(mapFileName);
        return 2;
    }
    
    mem_free(mapFileName);
    int seed;
    if (argc == 3) {
        if (sscanf(argv[2], "%d", &seed) != 1) {

            fprintf(stderr, "Error: second argument must be an integer");
        }
        if (seed >0){
            srand(seed);
        }
        else {
            srand(getpid());
        }
    }
    else {
        srand(getpid());
    }

    //initialize map 
    map_t* gameMap = map_initialize(mapFile);
    int goldPiles = map_distributeGold(gameMap, goldMinNumPiles, goldMaxNumPiles, goldTotal);

    //initalize hashtables to store players and specatators 
    hashtable_t* players= hashtable_new(26);
    struct spectator spec = {0};
    //0 players, 0 spectators upon creation of game
    int numPlayers = 0; 
    int numSpectators = 0;
    int ogNumPlayers = 0;
    //find number of rows and columns
    int nRows = map_getNumRows(gameMap);
    int nCols = map_getNumCols(gameMap);

    //initialize variables in game struct 
    master.goldRemaining = goldTotal;
    master.pilesRemaining = goldPiles;
    master.masterMap = gameMap;
    master.players = players;
    master.spectator = spec;
    master.numPlayers = numPlayers;
    master.numSpectators = numSpectators;
    master.ogNumPlayers = ogNumPlayers;
    master.playerOrder = mem_assert((malloc(sizeof(player_t*)*maxPlayers)), "Error can not create player order array");
    master.nRows = nRows; 
    master.nCols = nCols; 



    //call play_game
    play_game();


    //after game is played, clean up 
    fclose(mapFile);
    hashtable_delete(players, playerDelete);
    map_t* OGMaster = map_getOriginalMap(master.masterMap);
    map_delete(OGMaster);
    map_delete(master.masterMap);
    mem_free(master.playerOrder);


    //exit 
    return 0;

}
/* ***************** play_game **************** */
/* Caller provides: nothing
 * We: use the global game struct to initialize server and accept messages from client 
 * most of the game's functionality comes from editing the map held in the game struct 
 * We assume: game struct has been properly initialized 
 * We return: nothing if successful 
 * exit 3 if port can not be initialized
 * 
*/
int 
play_game() {

    //initialize port to play game on 
    //the log should be standard out

    log_init(stderr);
    int gamePort = message_init(stderr);    

    //if port initialization fails 
    if (gamePort == 0) {
        fprintf(stderr, "Error: unable to initialize port to play game on");
        exit(3);
    }
   
  
    printf("serverPort=%d\n", gamePort);

    //will terminate when gold = 0
    bool ok = message_loop(NULL, 0, NULL, NULL, handle_message);
    //send message to clients that game is over

    
    game_over();

    //de-establish connections
    log_done();
    message_done(); 

    return ok? 0 : 1;
}

/* ***************** handleMessage **************** */
/* Caller provides: argument, address message is from, string of message
 * We: determine what type of message has been received 
 * pass the message and its sender to the appropriate handler
 * return true if message_loop should terminate, otherwise return false
 * 
*/
bool 
handle_message(void* arg, const addr_t from, const char* message){

    if (master.goldRemaining > 0) {

        //handle spectator join
        if (strcmp(message, "SPECTATE") == 0) {
            return handle_newSpectator(arg, from, message);
        }
         //handle a new player trying to join
        else if (strncmp(message, "PLAY", 4) == 0) {  
            return handle_newPlayer(arg, from, message);
        }

        //handle player/spectator quit 
        else if (strcmp(message, "KEY Q") == 0) {
            return handle_playerQuit(arg, from, message);
        }

        //handle player move
        //check if it is a player asking ot move (a spectator can not move)
        //if key is not a move key, will call malformed message
        else if ((strncmp(message, "KEY", 3) == 0) && (hashtable_find(master.players, message_stringAddr(from)) != NULL)) {
            return handle_playerMove(arg, from, message);
        }

        //handle malformed message
        else if ((hashtable_find(master.players, message_stringAddr(from)) != NULL)) {
            return handle_malformedMessage(arg, from, message); 
        }
        else {
            return false;
        }
    }

    //return true to terminate game
    return true;
}
/* ***************** update_everyone **************** */
/* Updates master map, spectator's view and all players' views
 * also alerts spectator and players of current gold status 
 * at times second part may be redudant (ie gold does not change when someone joins etc)
*/
bool 
update_everyone(const addr_t collected, int amtGold) {
    
    struct playerGoldCollected player;
  
    player.collector = collected; 
    player.goldCollected = amtGold;

    //update all of the players
    hashtable_iterate(master.players, &player, update_player);
    //update spectator
    update_spectator();

    if (master.goldRemaining == 0) {
        return true;
    }
    
    return false;

}

/* ***************** update_Player **************** */
/* Updates the map of all players in the game 
 * called whenever anything changes (players move, gold is collected, someone joins/quits, etc)
*/
void 
update_player(void* arg, const char* key, void* item) {

    //figure out who, if anyone collected gold
    struct playerGoldCollected* pgc = arg;

    // Now you can access the members of pgc using the -> operator
    // char* collectorAddr = pgc->stringAddr;
    const addr_t collected = pgc->collector;
    int gold = pgc->goldCollected;
    

    //send message related to amount of gold
    player_t* currPlayer = (player_t*)item;

    if (getIsPlayerActive(currPlayer)) {
        //initalize the player's new view 
        map_updatePlayerView(master.masterMap, currPlayer);


        int goldCollected = 0;
       
        if (message_eqAddr(collected, getAddress(currPlayer))){
            goldCollected = gold;
        }
        

        int stringSize = snprintf(NULL,0, "GOLD %d %d %d", goldCollected, getGoldFound(currPlayer), master.goldRemaining) + 1;
        char* goldMessage= mem_assert(malloc(stringSize), "Error unable to allocate memory for message");
        //this is assuming the amount of gold a player has and the gold remaining has already been adjusted upon collection
        sprintf(goldMessage, "GOLD %d %d %d", goldCollected, getGoldFound(currPlayer), master.goldRemaining);
        message_send(getAddress(currPlayer) , goldMessage); 

        //send message with display 

        //change the player's map to the new view 
        //see if this should be there
        map_t* playerMap = getPlayerMap(currPlayer);


        char* playerMapString = map_turnIntoString(playerMap); 
        char* mapMessage = "DISPLAY \n"; 
        char* fullMessage = mem_assert((malloc(strlen(playerMapString)+strlen(mapMessage)+1)), "Error unable to allocate memory for message");
        strcpy (fullMessage, mapMessage);
        strcat(fullMessage, playerMapString); 
        message_send(getAddress(currPlayer), fullMessage);
        
        mem_free(playerMapString);
        mem_free(fullMessage);
        mem_free(goldMessage);
    }

}
/* ***************** update_Spectator **************** */
/* Call provides: nothing 
 * We return: nothing 
 * We do:
 * If there is a spectator in the game, send it a message about the gold remaining 
 * And update its view 
*/
void 
update_spectator() {

    if (master.numSpectators == 1) {
        //send gold message
        int stringSize = snprintf(NULL,0, "GOLD %d %d %d", 0, 0, master.goldRemaining) +1;
        char* goldMessage= mem_assert(malloc(stringSize), "Error unable to allocate memory for message");
        sprintf(goldMessage, "GOLD %d %d %d", 0, 0, master.goldRemaining);
        message_send(master.spectator.address, goldMessage);
        mem_free(goldMessage);
        //send display
        char* playerMapString = map_turnIntoString(master.masterMap); 
        char* mapMessage = "DISPLAY \n"; 
        char* fullMessage = mem_assert((malloc(strlen(playerMapString)+strlen(mapMessage)+1)), "Error unable to allocate memory for message");
        strcpy (fullMessage, mapMessage);
        strcat(fullMessage, playerMapString); 
        message_send(master.spectator.address, fullMessage);
        mem_free(fullMessage);
        mem_free(playerMapString);
    }

}


/* ***************** handle_newPlayer **************** */
/* Caller provides: option arg from player, address from the player, message from the player
 * We: create a new player and add them to the map
 * We return: nothing
*/
bool 
handle_newPlayer (void* arg, const addr_t from, const char* message) {
    
    const char* playerAddress = message_stringAddr(from);
    //ensure new players can be added to the game
    if ((master.ogNumPlayers <= maxPlayers)) {
        
        //if the player is not alraedy playing
        if ((hashtable_find(master.players,playerAddress)) == NULL) {
            //determine all values for the new player
            
            //allocate memory for playerName -5 for PLAY +1 for null terminator
            //deals with message being immutable
            char* messageCopy = mem_assert(malloc(strlen(message)+1) , "Error unable to allocate memory for message");
            strcpy(messageCopy, message);
            char* playerNamePart = messageCopy+5;
            char* playerName;
            if (playerNamePart != NULL) {
                // Allocate memory for playerName based on the extracted part
                playerName = mem_assert(malloc(strlen(playerNamePart) + 1) , "Error unable to allocate memory for player name");
                strcpy(playerName, playerNamePart);
                // Process playerName (truncate and replace invalid characters)
                if (strlen(playerName) > maxNameLength) {
                    playerName[maxNameLength] = '\0';
                }
                for (int i = 0; i < strlen(playerName); i++) {
                    if (!isgraph(playerName[i]) && !isblank(playerName[i])) {
                        playerName[i] = '_';
                    }
                }
            }
            mem_free(messageCopy);
            //check if the real name is only white space
            bool validName = false;
            for (int i = 0; i < strlen(playerName); i++) {
                if (!isspace(playerName[i])) {
                    validName = true;
                }
            }
            
            //if the player's name is valid (ie is not only white space) add them to game
            if (validName) {
                char playerID = (char)(65 + master.ogNumPlayers);

                //create the new player
                player_t* newPlayer = createNewPlayer(from, playerID, playerName, master.masterMap);
                //initializes player view and places it on master map

                //add the new player to the hashtable
                hashtable_insert(master.players, playerAddress, newPlayer);
                //add player to order array for purposes of outputting result later
                //add to array before incrementing num players for purposes of indexing
                master.playerOrder[master.ogNumPlayers] = newPlayer;
                //increment the number of players 
                master.ogNumPlayers++;  //this will NEVER decrease
                master.numPlayers++;    //this will decrease if someone quits

                int gridMessageSize = snprintf(NULL,0, "GRID %d %d", master.nRows, master.nCols)+1;
                char* gridMessage = mem_assert(malloc(gridMessageSize), "Error unable to allocate memory for message");
                sprintf(gridMessage, "GRID %d %d", master.nRows, master.nCols);
                //send size of grid to new client
                message_send(from, gridMessage);
                mem_free(gridMessage); 

                //send ok message
                int okMessageSize = snprintf(NULL,0, "OK %c",playerID)+1;
                char* okMessage = malloc(okMessageSize);
                sprintf(okMessage, "OK %c", playerID);
                message_send(from, okMessage);
                mem_free(okMessage);

                //update every player and spectator now that a new player has been added 
                //no one has collected gold upon the addition of a new player, so gold collected is 0
                int goldCollected = 0;
                //update everyone!! no one has collected gold
                //no need to change gold or piles remaining because no gold could have been collected
                bool terminate = update_everyone(message_noAddr(), goldCollected);
                return terminate;

            }
        //if the name is not valid, do not allow the player to join 
            else { 
                message_send(from, "QUIT Sorry - you must provide player's name.");
                //do not terminate loop
                return false;
            }
        }
       
    }
    //if there are max players in the game already, send message to client trying to join 
    else {
        //not sure if there's anything else i should do here
        message_send(from, "QUIT Game is full: no more players can join.");
        //do not terminate loop 
        return false;
    }
    return false; 

}
/* ***************** handle_newSpeactator **************** */
/* Caller provides: option argument from client, address from the player, message from the player
 * We return: nothing
 * We do:  
 * add the client who sent the message to the game as a spectator
 * If there is an existing spectator, we remove them from the game and alert them that they have been removed
*/
bool 
handle_newSpectator (void* arg, const addr_t from, const char* message) {

    //if there is not yet a spectator in the game
    if (master.numSpectators == 0) {
    //set the spectators address equal to the client who sent the message
        master.spectator.address = from;
        master.numSpectators = 1;
    }

    //if there is a spectator already
    else {
        addr_t formerAddr = master.spectator.address; 
        master.spectator.address = from; 
        char* quitMessage = "QUIT You have been replaced by a new spectator.";
        message_send(formerAddr, quitMessage);
    }

    //send grid message
    char* gridMessage = mem_assert(malloc(snprintf(NULL, 0, "GRID %d %d", master.nRows, master.nCols)+1), "Error unable to allocate memory for message");
    sprintf(gridMessage, "GRID %d %d", master.nRows, master.nCols);
    //send size of grid to new client
    message_send(from, gridMessage);
    mem_free(gridMessage);

    //update the spectator 
    update_spectator();
    //ask if i should update the players
    return false;

}
/* ***************** handle_playerQuit **************** */
/* Caller provides: optional argugment from client, address from the player, message from the player
 * We return nothing
 * We do: 
 * Remove the player who sent the message from the game
*/
bool 
handle_playerQuit(void* arg, const addr_t from, const char* message) {
    
    // Find the player who wants to quit
    player_t* wantsToQuit = hashtable_find(master.players, message_stringAddr(from));
    if (wantsToQuit != NULL) {
        //call map player quit
        map_playerQuit(master.masterMap, wantsToQuit);
        // Send message to player indicating it has quit
        message_send(from, "QUIT Thanks for playing!");

        //do not remove the player from the hashtable, just mark as inactive 
        setPlayerActive(wantsToQuit,false); 

        //update everyone 
        master.numPlayers = master.numPlayers - 1;
        int goldCollected = 0; 
        //no need to change gold or piles remaining because no gold could have been collected
        bool terminate = update_everyone(message_noAddr(), goldCollected);
        return terminate;

    } 
    else if (strcmp(message_stringAddr(from), message_stringAddr(master.spectator.address)) == 0) {
        // Say goodbye to the spectator
        message_send(from, "QUIT Thanks for watching!");

        master.numSpectators = 0;
        return false;
    }
    
    // No action needed for non-participants trying to quit
    return false;
}
/* ***************** handle_playerMove **************** */
/* Caller provides: optional argugment from client, address from the player, message from the player
 * We return nothing
 * We do: 
 * Move a player on the map based on their key stroke 
*/
bool 
handle_playerMove (void* arg, const addr_t from, const char* message) {
    //find the player who wants to move

    player_t* currPlayer = hashtable_find(master.players, message_stringAddr(from));

    char* messageCopy = mem_assert(malloc(strlen(message) + 1), "Error unable to allocate memory for message");
    strcpy(messageCopy, message);
    //find the character
    char* moveString = messageCopy+4;

    //if there is nothing after 'KEY ' reject the move
    if (strlen(moveString) != 1) {
        message_send(from, "Error: invalid move request");
    }

    char move = moveString[0];
    char moveLower = tolower(move);

    mem_free(messageCopy); 

    //send move request to map
    //map_move whatever checks if valid

    //ADJUST FOR CAPITAL LETTERS later
    int goldCollected = 0; 
    if (moveLower== 'h' || moveLower== 'l' || moveLower== 'j' || moveLower== 'k' || moveLower== 'y' || moveLower== 'u' || moveLower== 'b' || moveLower== 'n') {
        if (islower(move)) {
            if (map_validateMove(master.masterMap, currPlayer, move)){
                int newGold = map_playerMove(master.masterMap, currPlayer, move, master.goldRemaining, master.pilesRemaining, master.playerOrder);
                goldCollected += newGold;
                if (newGold!= 0) {
                    master.goldRemaining = master.goldRemaining - newGold; 
                    master.pilesRemaining = master.pilesRemaining - 1;
                }
            }
        }

        else {
            if (map_validateMove(master.masterMap, currPlayer, move)) {
                while (map_validateMove(master.masterMap, currPlayer, move)) {
                    int newGold = map_playerMove(master.masterMap, currPlayer, tolower(move), master.goldRemaining, master.pilesRemaining, master.playerOrder);
                    goldCollected += newGold; 
                    if (newGold != 0) {
                        master.goldRemaining = master.goldRemaining - newGold; 
                        master.pilesRemaining = master.pilesRemaining - 1;
                    }
                }
            }
        }

        printf("%d\n", goldCollected);

        return update_everyone(from, goldCollected);
    }
    else {
        handle_malformedMessage(arg, from, message);
    }
    return false;
    
}

/* ***************** handle_malformedMessage **************** */
/* Caller provides: optional argument, address who sent the message, the message
 * We return: nothing 
 * We: 
 * send a message to the player indicating they sent a malformed message
*/
bool 
handle_malformedMessage (void* arg, const addr_t from, const char* message) {

    char* malformedWarning = "ERROR unable to process message ";

    message_send(from, malformedWarning);

    //update everyone, no one has collected gold
    int goldCollected = 0;
    return update_everyone(message_noAddr(), goldCollected);
    
}
/* ***************** send_gameOverMessage **************** */
/* Caller provides: nothing 
 * We return: nothing 
 * We do: 
 * send players message about final state of game
*/
void 
send_gameOverMessage (void* arg, const char* key, void* item) {

    player_t* currPlayer = (player_t*)item; 
    if (getIsPlayerActive(currPlayer)) {
        char* gameOverMessage = (char*) arg;
        const addr_t sendTo = getAddress(currPlayer);
        message_send(sendTo, gameOverMessage);
    }
}

/* ***************** game_over **************** */
/* Caller provides: nothing 
 * We return: nothing 
 * We do: 
 * send players message about final state of game
*/
void 
game_over() {

    char* gameOverMessage = mem_assert(malloc(60*master.numPlayers +1) , "Error: unable to allocate memory for message");
    gameOverMessage[0] = '\0';
    strcat(gameOverMessage, "QUIT GAME OVER: \n"); 


    //add all player summarys to the string 
    for (int i = 0; i < master.ogNumPlayers ; i++) {
        if (getIsPlayerActive(master.playerOrder[i])) {
            char* playerResult = displayPlayer(master.playerOrder[i]);
            strcat(gameOverMessage, playerResult);
            mem_free(playerResult);
        }
    }

    hashtable_iterate(master.players, gameOverMessage, send_gameOverMessage);

    if (master.numSpectators != 0) {
        message_send(master.spectator.address, gameOverMessage);
    }

    mem_free(gameOverMessage);

}



