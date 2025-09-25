#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../libcs50/file.h"
#include "../libcs50/mem.h"
#include "../map.h"
#include "../player.h"
#include "../support/message.h"


/* **************************************** */
int main() {
  int goldRemaining = 200;
  int goldPilesLeft;
  FILE* fp = fopen("../maps/main.txt","r");
  if (fp == NULL) {
    fprintf(stdout,"Error opening file");
    return -1;
  }

  map_t* map = map_initialize(fp);

  fclose(fp);
  
  goldPilesLeft = map_distributeGold(map,2, 2, goldRemaining);
  char* username = malloc(sizeof(char)*10);
  char* strusername = "Aarav";
  strcpy(username,strusername);

  char* username1 = malloc(sizeof(char)*10);
  char* strusername1 = "Ishan";
  strcpy(username1,strusername1);

  const addr_t address = message_noAddr();
  player_t* player = createNewPlayer(address,'A',username,map);
  player_t* player1 = createNewPlayer(address,'B',username1,map);

  player_t** playerArray = malloc(3*sizeof(player_t*));
  playerArray[0] = player;
  playerArray[1] = player1;

  map_print(map);
  map_print(getPlayerMap(player1));

  int goldFromMove = 0;

  for (int i = 0; i<1; i++) {
    goldFromMove = map_playerMove(map,player,'j',goldRemaining,goldPilesLeft,playerArray);
    if (goldFromMove>0) {
      goldPilesLeft = goldPilesLeft - 1;
      goldRemaining = goldRemaining - goldFromMove;
    }
  }

  for (int i = 0; i<8; i++) {
    goldFromMove = map_playerMove(map,player,'l',goldRemaining,goldPilesLeft,playerArray);
    if (goldFromMove>0) {
      goldPilesLeft = goldPilesLeft - 1;
      goldRemaining = goldRemaining - goldFromMove;
    }
  }

  for (int i = 0; i<8; i++) {
    goldFromMove = map_playerMove(map,player1,'l',goldRemaining,goldPilesLeft,playerArray);
    if (goldFromMove>0) {
      goldPilesLeft = goldPilesLeft - 1;
      goldRemaining = goldRemaining - goldFromMove;
    }
  }

  for (int i = 0; i<8; i++) {
    goldFromMove = map_playerMove(map,player1,'j',goldRemaining,goldPilesLeft,playerArray);
    if (goldFromMove>0) {
      goldPilesLeft = goldPilesLeft - 1;
      goldRemaining = goldRemaining - goldFromMove;
    }
  }


  printf("Gold Remaining: %d\n",goldRemaining);
  printf("Gold Piles Left: %d\n",goldPilesLeft);

  map_updatePlayerView(map,player);
  map_updatePlayerView(map,player1);
  map_print(getPlayerMap(player1));
  map_print(getPlayerMap(player));
  map_print(map);

  char* mapString = map_turnIntoString(map);

  //deleting and freeing map
  map_t* OGMap = map_getOriginalMap(map);
  map_delete(OGMap);
  free(mapString);
  playerDelete(player);
  playerDelete(player1);
  free(playerArray);
  map_delete(map);


}