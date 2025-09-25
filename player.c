/*
CS50 Fall 2024
 Nuggets Final Project
Comments: player.c file contains module for players - holds attributes and has getters/setters
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "support/message.h"
#include "map.h"

char* strdup(const char*);

// Define player struct
typedef struct Player{
    addr_t address;
    char playerID;
    char* playerUsername;
    int goldFound;
    int xCoord;
    int yCoord;
    map_t* playerMap;
    bool isActive;
} player_t;

// Function to initialise a player
player_t* createNewPlayer(addr_t address, char playerID, char* playerUsername, map_t* masterMap) {
    
    player_t* player = (player_t*)malloc(sizeof(player_t));
    if (player == NULL) {
        fprintf(stderr, "Error: Unable to allocate memory for player\n");
        exit(2); //allocation error
    }

    // Initialise attributes
    // CHECK IF USERNAME LENGTH IS RESTRICTED IN SERVER OR NOT
    
    player->address = address;
    //player->playerUsername = strdup(playerUsername);
    player-> playerUsername = playerUsername;
    player->playerID = playerID;
    player->goldFound = 0;
    map_initPlayerView(masterMap, player);
    player->isActive = true;
    return player;
}

// remove player (free memory) except for portID (username is removed from map)
void playerDelete(void* player) {
    player_t* currPlayer = (player_t*)player;
    //free(currPlayer->address);
    free(currPlayer->playerUsername);
    map_delete(currPlayer->playerMap);
    free(player);
}

// Getters for player attributes
// I'm just going to write all of them for now, we can get rid of any we don't need.
addr_t getAddress(player_t* player) {
    return player->address;
}

char getPlayerID(player_t* player) {
    return player->playerID;
}

char* getPlayerUsername(player_t* player) {
    return player->playerUsername;
}

int getGoldFound(player_t* player) {
    return player->goldFound;
}

int getXCoord(player_t* player) {
    return player->xCoord;
}

int getYCoord(player_t* player) {
    return player->yCoord;
}

map_t* getPlayerMap(player_t* player) {
    return player->playerMap;
}

bool getIsPlayerActive(player_t* player) {
    return player->isActive;
}



// Setters for player attributes
void setGoldFound(player_t* player, int goldFound) {
    player->goldFound = goldFound;
}

void setXCoord(player_t* player, int xCoord) {
    player->xCoord = xCoord;
}

void setYCoord(player_t* player, int yCoord) {
    player->yCoord = yCoord;
}


void setPlayerMap(player_t* player, map_t* map) {
	player->playerMap = map;
}

void setPlayerActive(player_t* player, bool isPlayerActive) {
    player->isActive = isPlayerActive;
}

// Player toString
char* displayPlayer(player_t* player) {
    char* displayMessage = malloc(sizeof(char) * 60); 
    if (displayMessage == NULL) {
        fprintf(stderr, "Error: Unable to allocate memory for display message\n");
        exit(EXIT_FAILURE);
    }

    sprintf(displayMessage, "%c       %d %s\n", getPlayerID(player), getGoldFound(player), getPlayerUsername(player));

    return displayMessage;
}
