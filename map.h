#ifndef MAP_H
#define MAP_H

#include <stdbool.h>
#include "player.h"


/******************************************************************************/
/* Square: struct to hold information about each individual location within map.
*/
typedef struct Square Square;

/****************************************************************/
/* map_t: struct to represent game map. Holds many Square structs.
*/
typedef struct map map_t;

typedef struct Player player_t;

/* getter methods*/
int map_getNumRows(map_t* map);
int map_getNumCols(map_t* map);
char map_getType(map_t* map, int x, int y);
int map_getGoldAtCoord(map_t* map, int goldRemaining, int goldPilesLeft);

/******* map_initialize *******/
/* 
function to initialize a new map after it's loaded in from a file
sets all the values of this map to the [x][y] of the respective file
sets the number of rows and columns in the master map
*/
map_t* map_initialize(FILE* fp);

/******* map_delete *******/
/* 
deletes an instance of a map and frees all the memory associated with it
*/
void map_delete(map_t* map);

/******** map_print ********/
/* 
prints out the grid of a map as a 2D array of characters, no need to free any memory
*/
void map_print(map_t* map);

/********************* map_validateMove *********************/
/* 
given a key that indicates where a player should move
this function checks wether the move is valid or if they are moving into a wall or invalid move spot
returns true if the move is valid, returns false if the move is invalid
*/
bool map_validateMove(map_t* map, player_t* player, char key);

/******************************* map_distributeGold ********************************/
/* 
loops through the full master map and randomly distributes gold across the map
*/
int map_distributeGold(map_t* map, int minGoldPiles, int maxGoldPiles, int maxGold);

/***************** map_isSpotVisible *****************/
/* 
checks wether a spot based on x and y coordinates is visible to a player at any given time
returns true if the spot is visible, returns false if the spot is visible
*/
bool map_isSpotVisible(map_t* map, player_t* player, int x, int y);

/****************** map_initPlayerView ******************/
/* 
initializes the initial player view when they are dropped into a game
calculates visibility for all the spots arounds them and makes those spots known
returns the map of what they can currently view
*/
map_t* map_initPlayerView (map_t* map, player_t* player);

/***************** map_playerView *****************/
/* 
called after every player move or any opponent player move
refreshes a player view to update their current visibilities and old visibilities
*/
void map_updatePlayerView(map_t* map, player_t* player);

/**************************************** map_playerMove ****************************************/
/* 
based on a key recieved from the client
physically moves the player one square or multiple squares for a capital letter
also collects gold and swaps with other players when moving over another player
playerMove will always run if a move is a valid
*/
int map_playerMove(map_t* map, player_t* player, char key, int goldRemaining, int pilesRemaining, player_t** playerArray);

/******** map_turnIntoString ********/
/* 
turns the map into a string representation
with the next row being represented as a newline character
*/
char* map_turnIntoString(map_t* map);

/******** map_playerQuit ********/
/* 
function to take a map and a player and remove that player from the map
for when they want to quit out of the game
*/
void map_playerQuit(map_t* map, player_t* player);

/******** map_capitalLetterPlayerMove ********/
/* 
function that runs a while loop of a certain player movement until you can no longer move along that path
takes in a capital letter as a key to indicate this repeated movement
*/
int map_capitalLetterPlayerMove(map_t* map, player_t* player, char key, int goldRemaining, int pilesRemaining, player_t** playerArray);

/******** map_getOriginalMap ********/
/* 
returns a map_t* type representing the original unchanged map
*/
map_t* map_getOriginalMap(map_t* map);

/******** map_save ********/
/* 
returns a 2D character array that represents the map that is passed in, need to free the array
*/
char** map_save(map_t* map);


/******** map_free2DArray ********/
/* 
free's the 2D array associated with a map, 2D array will often be result of map_save
*/
void map_free2DArray(map_t* map, char** characterMap);

#endif // __MAP_H
