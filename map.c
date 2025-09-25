/*
 *  map.c CS50 module
 *
 *  November 2024
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
// #include "message.h"
// #include "log.h"
// #include "libcs50/hashtable.h"
#include "libcs50/mem.h"
#include "libcs50/file.h"
#include <ctype.h>
#include "player.h"
#include "map.h"
#include <string.h>
#include <math.h>

/* ***************** fnction prototypes **************** */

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

/* ***************** local data types **************** */

// The Square struct holds information about a square
// It includes what type the square holds, if it's visible, and if it's a known square
typedef struct Square
{
  char type;
  int visibility;
  int known;
} Square;

// The map sturct holds a grid of squares that represent the map
// Holds another map which is the original map unchanged
// An integer representing the number of rows and columns
typedef struct map
{

  Square **grid;
  map_t *originalMap;
  int numRows;
  int numCols;

} map_t;

// function to initialize a map from a file, assumes file has been opened
map_t *map_initialize(FILE *fp)
{

  // allocates space for a map structure
  map_t *map = malloc(sizeof(map_t));
  if (map == NULL)
  {
    return NULL;
  }

  // determines the number of rows of the map based on lines in the file
  map->numRows = file_numLines(fp);
  char *line = NULL;
  line = file_readLine(fp);
  // determines the number of columns in the map based on the length of the first line
  map->numCols = strlen(line);
  rewind(fp); // so it goes back to the start of the file
  free(line); // free's allocated line

  // allocates space for the grid of squares
  map->grid = malloc(map->numRows * sizeof(Square *));

  // loops through all rows and columns
  for (int x = 0; x < map->numRows; x++)
  {
    // allocates a square for each column
    map->grid[x] = malloc(map->numCols * sizeof(Square));
    line = file_readLine(fp); // reads in the first line

    for (int y = 0; y < map->numCols; y++)
    { // loops through the line
      Square newSquare;
      // sets the type of the square to the line
      newSquare.type = line[y];
      // defaults every value to known and visible, will be reset for player map later
      newSquare.visibility = 1;
      newSquare.known = 1;
      // assigns the new square created to the grid
      map->grid[x][y] = newSquare;
    }
    // frees the line to be allocated again
    free(line);
  }
  // makes the original map a copy of the current map
  map->originalMap = map_copy(map);

  return map;
}

// function to distribute gold across a map
int map_distributeGold(map_t *map, int minGoldPiles, int maxGoldPiles, int maxGold)
{

  int goldPilesRemaining;
  int totalGoldPiles;

  // determines the amount of Gold Piles on this map based on a number in between min and max piles
  totalGoldPiles = minGoldPiles + rand() % (maxGoldPiles - minGoldPiles + 1);

  // creates a counter variable to keep track of gold piles left to distribute
  goldPilesRemaining = totalGoldPiles;

  // calculates how many squares there on the map
  int totalSquares = map->numRows * map->numCols;
  // determines a chance per square of gold to drop there
  double chancePerSquare = (double)totalGoldPiles / totalSquares;
  double randomNumber;

  // while there are still gold piles left to drop
  while (goldPilesRemaining > 0)
  {
    // loop through the map
    for (int x = 0; x < map->numRows; x++)
    {
      for (int y = 0; y < map->numCols; y++)
      {
        // if the type is a blank square
        if (map->grid[x][y].type == '.')
        {
          // calculate a chance that the gold can drop at this spot
          randomNumber = (double)rand() / RAND_MAX;

          // if the random number is below the threshold, drop a gold pile here
          if (randomNumber < chancePerSquare)
          {
            map->grid[x][y].type = '*';
            goldPilesRemaining = goldPilesRemaining - 1;
          }
        }
      }
    }
  }

  // return the total number of gold piles that was determined at the start
  return totalGoldPiles;
}

// determines how much gold is at a spot when picked up by a player
int map_getGoldAtCoord(map_t *map, int goldRemaining, int goldPilesRemaining)
{

  if (goldPilesRemaining == 1) {
    return goldRemaining;
  }
  else if (goldPilesRemaining == 0) {
    return goldRemaining;
  }
  //calculate average amount of gold for every pile
  int goldInCurrentPile = (goldRemaining/goldPilesRemaining)-2;
  //see if this is the last gold pile
  

  //return the amount of gold to be collected
  return goldInCurrentPile;
}

// function to print a map to a 2D character array
void map_print(map_t *map)
{
  // allocates memory for a 2D character array
  char **characterGrid = malloc(sizeof(char *) * map->numRows);
  // loops through rows and columns
  for (int x = 0; x < map->numRows; x++)
  {
    // allocates a character array inside each larger array according to number of columns
    characterGrid[x] = malloc(sizeof(char) * (map->numCols + 1));
    for (int y = 0; y < map->numCols; y++)
    {
      // if the spot is known, print out it's type
      if (map->grid[x][y].known == 1)
      {
        characterGrid[x][y] = map_getType(map, x, y);
      }
      // if the spot is not known, print out an empty space
      else
      {
        characterGrid[x][y] = ' ';
      }
    }
    // add a null terminator to the end
    characterGrid[x][map->numCols] = '\0';
    // print and free that line
    printf("%s\n", characterGrid[x]);
    free(characterGrid[x]);
  }
  // free the whole character grid
  free(characterGrid);
}

// same functioanlity as map print except saves it to a 2D character array
char **map_save(map_t *map)
{
  // reference map_print for logic, but map_save's array needs to be freed later
  // map_save doesn't print anything when called, simply accumalates and returns a 2D array
  char **characterGrid = malloc(sizeof(char *) * map->numRows);
  for (int x = 0; x < map->numRows; x++)
  {
    characterGrid[x] = malloc(sizeof(char) * (map->numCols + 1));
    for (int y = 0; y < map->numCols; y++)
    {
      if (map->grid[x][y].known == 1)
      {
        characterGrid[x][y] = map_getType(map, x, y);
      }
      else
      {
        characterGrid[x][y] = ' ';
      }
    }
    characterGrid[x][map->numCols] = '\0';

    // printf("%s\n",characterGrid[x]);
  }

  return characterGrid;
}

// turns a map into a char* string represenation of the map
char *map_turnIntoString(map_t *map)
{
  // allocates a 2D character array using map_save, declared just above
  char **characterGrid = map_save(map);
  // allocates a long string the size of the amount of squares in the grid
  char *mapString = malloc(sizeof(char) * map->numRows * (map->numCols + 1) + 5);
  int index = 0;
  // loops through the full passed in map
  for (int x = 0; x < map->numRows; x++)
  {
    for (int y = 0; y < map->numCols; y++)
    {
      // sets the string at a certain index to a character
      // representing the value at that location in the original map
      mapString[index] = characterGrid[x][y];
      // increments index by 1 for each character
      index++;
    }
    // after every row looped through, sets the last value as a new line character
    mapString[index] = '\n';
    // increments index
    index++;
  }
  // adds null terminator to end of string
  mapString[index] = '\0';
  // frees the allocated characterGrid
  map_free2DArray(map, characterGrid);
  return mapString; // remember to free
}

// validates a move based on a key passed in for a certain player, based on their current location
bool map_validateMove(map_t *map, player_t *player, char key)
{
  // if the key is a alphabetic character, start checking, if not return false
  if (isalpha(key))
  {
    // make the key lowercase
    int newKey = tolower(key);
    int tempX;
    int tempY;
    // identify the player's x and y coordinates
    int playerX = getXCoord(player);
    int playerY = getYCoord(player);

    // if the key is l
    if (newKey == 'j')
    {
      // set a temp location based on the theoretical move
      tempX = playerX + 1;
      tempY = playerY;
      // check if the result of the move is a valid space
      //  a valid space would be a gold location, passageway, or empty space
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {

        // if the move would be valid, return true
        return true;
      }
      else
      {
        // if the move would be invalid, return false
        return false;
      }
    }
    // do the same for every movement key, reference the 'l' move if statement for more detail
    else if (newKey == 'k')
    {
      tempX = playerX - 1;
      tempY = playerY;
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {
        return true;
      }
      else
      {
        return false;
      }
    }
    else if (newKey == 'h')
    {
      tempX = playerX;
      tempY = playerY - 1;
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {
        return true;
      }
      else
      {
        return false;
      }
    }

    else if (newKey == 'l')
    {
      tempX = playerX;
      tempY = playerY + 1;
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {
        return true;
      }
      else
      {
        return false;
      }
    }

    else if (newKey == 'n')
    {
      tempX = playerX + 1;
      tempY = playerY + 1;
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {
        return true;
      }
      else
      {
        return false;
      }
    }

    else if (newKey == 'y')
    {
      tempX = playerX - 1;
      tempY = playerY - 1;
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {
        return true;
      }
      else
      {
        return false;
      }
    }

    else if (newKey == 'u')
    {
      tempX = playerX - 1;
      tempY = playerY + 1;
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {
        return true;
      }
      else
      {
        return false;
      }
    }

    else if (newKey == 'b')
    {
      tempX = playerX + 1;
      tempY = playerY - 1;
      if (map->grid[tempX][tempY].type == '.' || map->grid[tempX][tempY].type == '*' ||
          isalpha(map->grid[tempX][tempY].type) || map->grid[tempX][tempY].type == '#')
      {
        return true;
      }
      else
      {
        return false;
      }
    }
  }
  return false;
}

// function to move a player to a new square based on a key
int map_playerMove(map_t *map, player_t *player, char key, int goldRemaining, int pilesRemaining, player_t **playerArray)
{
  int goldCollected = -1;
  int index = -1;
  // if the move is a valid move based on the key and the player location
  if (map_validateMove(map, player, key))
  {
    goldCollected = 0;
    int oldX;
    int oldY;
    int tempX;
    int tempY;
    // set the player's x and y coords to a temporary integer
    int playerX = getXCoord(player);
    int playerY = getYCoord(player);
    // based on the key passed in, change a temporary pair of integers to reflect their move
    if (key == 'h')
    {
      tempX = playerX;
      tempY = playerY - 1;
    }
    else if (key == 'l')
    {
      tempX = playerX;
      tempY = playerY + 1;
    }
    else if (key == 'k')
    {
      tempX = playerX - 1;
      tempY = playerY;
    }
    else if (key == 'j')
    {
      tempX = playerX + 1;
      tempY = playerY;
    }

    else if (key == 'n')
    {
      tempX = playerX + 1;
      tempY = playerY + 1;
    }

    else if (key == 'y')
    {
      tempX = playerX - 1;
      tempY = playerY - 1;
    }

    else if (key == 'u')
    {
      tempX = playerX - 1;
      tempY = playerY + 1;
    }

    else if (key == 'b')
    {
      tempX = playerX + 1;
      tempY = playerY - 1;
    }

    // player hasn't moved yet so set their old spot to a blank space
    map->grid[playerX][playerY].type = map->originalMap->grid[playerX][playerY].type;

    // save the old coords of player
    oldX = playerX;
    oldY = playerY;
    // now we have made the player move, but not updated map
    playerX = tempX;
    playerY = tempY;
    // if there is gold at the spot they've moved too, "pick it up"
    if (map->grid[playerX][playerY].type == '*')
    {
      // determine the amount of gold collected based on the function defined above
      goldCollected = map_getGoldAtCoord(map, goldRemaining, pilesRemaining);
      // set a player's gold found to increment according to the amount of gold picked up
      setGoldFound(player, getGoldFound(player) + goldCollected);
      // move the player on the map to their new location
      map->grid[playerX][playerY].type = getPlayerID(player);
    }
    // if a player moves into another player, it swaps their positions
    else if (isalpha(map->grid[playerX][playerY].type))
    {
      char otherPlayer = map->grid[playerX][playerY].type;
      char thisPlayer = getPlayerID(player);
      

      index = tolower(otherPlayer) - 'a';
      setXCoord(playerArray[index], oldX);
      setYCoord(playerArray[index], oldY);
      // set the spot they previously were on to the other player's ID
      map->grid[oldX][oldY].type = otherPlayer;
      // set the spot they've moved to their respective character
      map->grid[playerX][playerY].type = thisPlayer;


      //calculate how much gold needs to be stolen from a player
      /*int goldStolen = (rand()%getGoldFound(playerArray[index]))+1;

      //increment the gold of the moving player to add the gold stolen
      setGoldFound(player,getGoldFound(player)+goldStolen);

      //increment the gold of the player who's gold was stolen to subtract from their gold total
      setGoldFound(playerArray[index],getGoldFound(playerArray[index])-goldStolen);*/

    }
    else
    {
      map->grid[playerX][playerY].type = getPlayerID(player);
    }
    // physically set their x and y coords to reflect the changes in the move
    setXCoord(player, playerX);
    setYCoord(player, playerY);

    if (index >= 0)
    {
      map_updatePlayerView(map, playerArray[index]);
    }
    map_updatePlayerView(map, player);

  }
  // update the player's view to reflect these changes and recaculate visibility
  
  return goldCollected;
}

// if a key passed in is a capital letter, call a while loop of player_move until the move is no longer valid
int map_capitalLetterPlayerMove(map_t *map, player_t *player, char key, int goldRemaining, int pilesRemaining, player_t **playerArray)
{
  int goldCollected = 0;
  while (map_validateMove(map, player, tolower(key)))
  {
    // keep on updating their gold collected along the path
    goldCollected += map_playerMove(map, player, tolower(key), goldRemaining, pilesRemaining, playerArray);
  }
  // return the amount of gold they collected in this map
  return goldCollected;
}

// initializes a player view and places them on the map when their player has been created
map_t *map_initPlayerView(map_t *map, player_t *player)
{
  // setPlayerMap(player,map);
  bool playerPlaced = false;
  double randomNumber;
  // check if their an above zero number of rows and columns, is the map valid check
  if (map->numRows <= 0 || map->numCols <= 0)
  {
    printf("Something went wrong with num rows or cols");
    exit(3);
  }

  // while a player has not been placed yet, loop
  while (!playerPlaced)
  {
    // for loop through the whole map
    for (int x = 0; x < map->numRows; x++)
    {
      for (int y = 0; y < map->numCols; y++)
      {
        // if the space on the map is empty
        if (map->grid[x][y].type == '.')
        {
          // calculate a random chance for them to be dropped on the spot
          randomNumber = (double)rand() / RAND_MAX;

          // if the random number of between 0.0 and 1.0 is below the percentage threshold, put the player there
          if (randomNumber < (0.05))
          {
            // sets their x and y coordinates
            setXCoord(player, x);
            setYCoord(player, y);
            // sets the master map to add the player to the x,y coords specified
            map->grid[x][y].type = getPlayerID(player);
            playerPlaced = true;
            // break out of the loop
            break;
          }
        }
        if (playerPlaced)
        {
          // if the player has been placed, break out of the while loop
          break;
        }
      }
    }
  }

  // create a new map for the player that is a copy of the old map
  map_t *playerMap = map_copy(map);

  // loop through the map
  for (int x = 0; x < map->numRows; x++)
  {
    for (int y = 0; y < map->numCols; y++)
    {
      // if the spot on the map is visible to the player
      if (map_isSpotVisible(map, player, x, y))
      {
        // make sure the player map knows this spot is visible and known to the player
        playerMap->grid[x][y].known = 1;
        playerMap->grid[x][y].visibility = 1;
      }
      else
      {
        // if a spot is not visible on initialization, this spot is not known or visible for now
        playerMap->grid[x][y].known = 0;
        playerMap->grid[x][y].visibility = 0;
      }
    }
  }
  // set the player's map to the playerMap with their inidivual visibilites
  setPlayerMap(player, playerMap);

  return playerMap;
}

// updates a player move, to be used after any player moves or anything happens on the screen
void map_updatePlayerView(map_t *map, player_t *player)
{
  // set a temp map pointing to player's map
  map_t *tempMap = getPlayerMap(player);
  // loop through the map
  for (int x = 0; x < map->numRows; x++)
  {
    for (int y = 0; y < map->numCols; y++)
    {
      // make every type of the player's map to the overall map
      if (tempMap->grid[x][y].type == '@')
      {
        tempMap->grid[x][y].type = tempMap->grid[x][y].type;
      }
      if (tempMap->grid[x][y].type == getPlayerID(player))
      {
        tempMap->grid[x][y].type = '@';
      }
      else
      {
        tempMap->grid[x][y].type = map->grid[x][y].type;
      }

      // reset all visibility
      tempMap->grid[x][y].visibility = 0;
    }
  }
  // loops through the map again
  for (int x = 0; x < map->numRows; x++)
  {
    for (int y = 0; y < map->numCols; y++)
    {
      // calcualte visibility for each spot
      if (map_isSpotVisible(map, player, x, y))
      {
        // set that spot to visible and known to the player
        tempMap->grid[x][y].known = 1;
        tempMap->grid[x][y].visibility = 1;
      }
    }
  }

  // loop through the map, once more only I promise
  for (int x = 0; x < map->numRows; x++)
  {
    for (int y = 0; y < map->numCols; y++)
    {
      // if a spot is known to a player but not visible anymore
      if (tempMap->grid[x][y].visibility == 0 && tempMap->grid[x][y].known == 1)
      {
        // if that spot is a gold spot or a player stands on the spot
        if (tempMap->grid[x][y].type == '*' || isalpha(tempMap->grid[x][y].type))
        {
          // set the player's view of this spot to be a empty space, but not blank
          // this means theyll be able to see there is a spot but not any gold or players on the spot
          tempMap->grid[x][y].type = map->originalMap->grid[x][y].type;
        }
      }
    }
  }

  for (int x = 0; x < map->numRows; x++)
  {
    for (int y = 0; y < map->numCols; y++)
    {
      // make every type of the player's map to the overall map
      if (tempMap->grid[x][y].type == getPlayerID(player))
      {
        tempMap->grid[x][y].type = '@';
      }
    }
  }

  tempMap->grid[getXCoord(player)][getYCoord(player)].type = '@';

  // set the player map to this tempMap we have adjusted for visibilities and such
  setPlayerMap(player, tempMap);
}

// when a player quits, this function removes them from map
void map_playerQuit(map_t *map, player_t *player)
{
  // get's the player's x and y coordinates
  int x = getXCoord(player);
  int y = getYCoord(player);
  // if the type at that x y coordinate is the character's ID
  if (map->grid[x][y].type == getPlayerID(player))
  {
    // set that spot to a blank spot to indicate a player has left the game
    map->grid[x][y].type = '.';
  }
}

// function to create a proper deep copy of a map
map_t *map_copy(map_t *map)
{
  // Allocate memory for the new map
  map_t *new_map = malloc(sizeof(map_t));
  if (new_map == NULL)
  {
    return NULL;
  }

  // sets the new maps rows and columns to the same as the old map
  new_map->numRows = map->numRows;
  new_map->numCols = map->numCols;

  // allocates space for the new map based on the size of an array of squares * number of rows
  new_map->grid = malloc(new_map->numRows * sizeof(Square *));

  // loops through the rows and columns of the map
  for (int x = 0; x < map->numRows; x++)
  {
    new_map->grid[x] = malloc(new_map->numCols * sizeof(Square));
    // Copy each square from the original map to the new map
    for (int y = 0; y < new_map->numCols; y++)
    {
      // set the square at the old map to the new map at the x y coordinates
      new_map->grid[x][y] = map->grid[x][y];
    }
  }
  // return this new map which represents a copy of the map passed into the function
  return new_map;
}

// deletes a map and frees all the memory allocated within it
void map_delete(map_t *map)
{

  // make sure to call map delete for the overall map
  // and the originalMap that exists within each map struct

  // loops through the number of rows in the map
  for (int i = 0; i < map->numRows; i++)
  {
    // frees the array of squares present in each row of the map
    free(map->grid[i]);
  }
  // frees the whole grid
  free(map->grid);
  // frees the full map struct itself
  free(map);
}

// calculates wether a given x y coordinate is visible to any player
// based on their current position and any obstacles in their path
bool isRoomSpot(map_t* map, int x, int y) {
  if (x>=map->numRows || y >= map->numCols || x < 0 || y<0) {
    return false;
  }
  else {
    if (map->grid[x][y].type == '.' || map->grid[x][y].type == '*'|| 
            isalpha(map->grid[x][y].type) || map->grid[x][y].type == '|' || map->grid[x][y].type == '-') {
                return true;
    } else {
        return false;
    }
  }
}

bool isGridPoint(float checkX, float checkY) {
    if ((ceil(checkX) == checkX) && ceil(checkY) == checkY) {
        return true;
    } else {
        return false;
    }
}

//calculates wether a given x y coordinate is visible to any player 
//based on their current position and any obstacles in their path
bool map_isSpotVisible(map_t* map, player_t* player, int x, int y) {

    
    int px = getXCoord(player);
    int py = getYCoord(player);
    float dX = (px-x);
    float dY = (py-y);
    float dydx;
    float b;
    int x_naught;
    int x_f;
    int y_naught;
    int y_f;
    float visibilityRadius = 7;
    float radius = (float) sqrt(pow(dX,2) + pow(dY, 2));
    if (radius > visibilityRadius) { 
      return false; 
    }

    // vertical line
    if ((int)dX == 0) { 
        x_naught = fminf(x, px);
        x_f = fmaxf(x, px);
        y_naught = fminf(y, py);
        y_f = fmaxf(y, py);
        // if (dY > 0) {
        //     y_naught = y;
        //     y_f = py;
        // } else {
        //     y_naught = py;
        //     y_f = y;
        // }
    // horizontal line
    } else if ((int)dY == 0) { 
        y_naught = fminf(y, py);
        y_f = fmaxf(y, py);
        x_naught = fminf(x, px);
        x_f = fmaxf(x, px);
        // if (dX > 0) {
        //     x_naught = x;
        //     x_f = px;
        // } else {
        //     x_naught = px;
        //     x_f = x;
        // }
    // diagonal line
    } else { 
        dydx = (dY/dX);
        b = py - (dydx * px);
        x_naught = fminf(x, px);
        x_f = fmaxf(x, px);
        y_naught = fminf(y, py);
        y_f = fmaxf(y, py);
        if (dX > 0) {
            x_naught = x;
            x_f = px;
        } else if (dX < 0) {
            y_naught = py;
            y_f = y;
        }

        if (dY > 0) {
            y_naught = y;
            y_f = py;
        } else if (dY < 0){
            y_naught = py;
            y_f = y;
        }
    }

    for (; x_naught < x_f; x_naught++) {
        float newY;
        // horizontal line
        if ((int)dY == 0) {
            newY = py;
        } else {
            newY = dydx * x_naught + b;
        }

        // check if it's a gridpoint
        if (isGridPoint(x_naught, newY)) {
            if (!(isRoomSpot(map, x_naught, newY))) {
                return false;
            }
        // if it isn't a gridpoint, check top and bottom
        } else {
            if (!(isRoomSpot(map, x_naught, floor(newY)) || isRoomSpot(map, x_naught, ceil(newY)))) {
                return false;
            }
        }
    }
    for(; y_naught < y_f; y_naught++) {
        float newX;
        // vertical line
        if ((int)dX == 0) {
            newX = px;
        } else {
            newX = (y_naught - b) / (dydx);
        }

        // check if it's a gridpoint
        if(isGridPoint(newX, y_naught)) {
            if (!(isRoomSpot(map, newX, y_naught))) {
                return false;
            }
        // if it isn't a gridpoint, check left and right
        } else {
            if (!(isRoomSpot(map, floor(newX), y_naught) || isRoomSpot(map, ceil(newX), y_naught))) {
                return false;
            }
        }
    }
    return true;
}


void map_free2DArray(map_t *map, char **characterMap)
{
  for (int i = 0; i < map->numRows; i++)
  {
    // frees the array of characters present in each row of the map
    free(characterMap[i]);
  }
  // frees the whole grid
  free(characterMap);
}

// returns number of rows in a map
int map_getNumRows(map_t *map)
{
  return map->numRows;
}

// returns number of columns in a map
int map_getNumCols(map_t *map)
{
  return map->numCols;
}

// returns the character type at any x y coordinate on a map
char map_getType(map_t *map, int x, int y)
{
  return map->grid[x][y].type;
}

// returns a map type representing the original map in any map struct
map_t *map_getOriginalMap(map_t *map)
{
  return map->originalMap;
}
