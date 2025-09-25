#ifndef PLAYER_H
#define PLAYER_H

//#include <support/message.h>
#include "map.h"

typedef struct sockaddr_in addr_t;

/******************************************************************************/
/* player_t: struct to hold all information about each player.
*/
typedef struct Player player_t;

/* map_t: struct to hold all information about a map
*/
typedef struct map map_t;



/* getter methods*/

//returns an address type of address
addr_t getAddress(player_t* player);

//returns the player's ID as a singular character, like 'A' or 'B'
char getPlayerID(player_t* player);

//returns the full username of a player like 'NuggetMaster1234'
char* getPlayerUsername(player_t* player);

//returns the amount of gold an inidividual player has found
int getGoldFound(player_t* player);

//returns the x-coordinate of a player
int getXCoord(player_t* player);

//returns the y-coordinate of a player
int getYCoord(player_t* player);

//returns the player's current map that displays what they can see and the spots they know
map_t* getPlayerMap(player_t* player);

bool getIsPlayerActive(player_t* player);

/* setter methods*/

//sets the amount of gold a player has found to a new integer
void setGoldFound(player_t* player, int goldFound);

//sets the x-coordinate of a player, allows them to move laterally
void setXCoord(player_t* player, int xCoord);

//sets the y-coordinate of a player, allows them to move vertically
void setYCoord(player_t* player, int yCoord);

//sets a player's player-specific map to a new specified map
void setPlayerMap(player_t* player, map_t* map);

void setPlayerActive(player_t* player, bool isPlayerActive);


/* initializes a new player given a set of parameters like their ID and username and current coords */
player_t* createNewPlayer(addr_t address, char playerID, char* playerUsername, map_t* masterMap);
/* playerDelete deletes a player and all the memory they have allocated */
void playerDelete(void* player);
/* displayPlayer */
char* displayPlayer(player_t* player);



#endif // __MAP_H