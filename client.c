/* 
 *  client.c CS50 module 
 *  
 *  November 2024 
 * 
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include "support/message.h"
#include "support/log.h"
#include <ncurses.h>

/******************* Local types **********************/
struct clientUser {
    addr_t* serverp;          // pointer to server address
    bool isPlayer;            // identifies user as player or spectator
    char letter;              // player letter key, if applicable
    char status[100];         // current status from GOLD message
    bool errorReceived;       // flags an error
    const char* quitMessage;  // to be displayed after exiting 
};

/* ***************** Function prototypes **************** */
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

/************************* main **************************/
/* Caller provides: 
 *  hostname, port number, and optional username if the user is 
 *  acting as a player
 * We do:
 *  parse arguments
 *  initialize message/log modules and curses
 *  send initial messages to server and start a message loop
 * We return:
 *  status code depending on result of message loop
 */
int main(const int argc, char* argv[])
{
    // check for valid numbers of arguments
    if (argc != 3 && argc != 4) {
        fprintf(stderr, "Usage: ./client hostname port [username]\n");
        exit(1);
    }

    if (message_init(NULL) == 0) {
        exit(2); // failure to initialize message module
    }

    // commandline provides address for server
    const char* serverHost = argv[1];
    const char* serverPort = argv[2];
    addr_t server;  // address of the server
    if (!message_setAddr(serverHost, serverPort, &server)) {
        fprintf(stderr, "can't form address from %s %s\n", serverHost, serverPort);
        exit(3); // bad hostname/port
    }

    // initialize log
    log_init(stderr);

    // initialize curses
    initialize_curses();

    // make a player struct
    struct clientUser* user = malloc(sizeof(struct clientUser));
    if (user == NULL) {
        printf("Memory allocation failed.\n");
        exit(4);
    }
    // assign the address pointer 
    user->serverp = &server;

    // send initial 'PLAY' or 'SPECTATE' message
    if (argc == 4) {
        char* playername = argv[3];
        user->isPlayer = true;  // update player status
        send_playMessage(server, playername);
    } 
    else {
        user->isPlayer = false;
        send_spectateMessage(server);
    }

    // start message loop to begin handling messages from server
    bool ok = message_loop(user, 0, NULL, handle_input, handle_message);

    // close modules and free memory
    message_done();
    log_done();
    free(user);

    // print quit message
    printf("%s\n", user->quitMessage);

    return ok? 0 : 1;
}

/*********************** initialize_curses **********************/
/* initializes curses according to client requirements 
 *
 * Caller is responsible for:
 *  exiting curses using endwin() before end of program (calling 
 *  handle_quitMessage also achieves this)
 */
static void initialize_curses()
{
    initscr();  // initialize the screen
    cbreak();   // accept keystrokes immediately
    noecho();   // don't echo characters to the screen
}

/********************** send_playMessage **********************/
/* Caller provides:
 *  server address and playername
 * We do:
 *  make and send a message of the form 'PLAY playername'
 *  exit if invalid server address
 */
void send_playMessage(addr_t server, char* playername)
{
    if(!message_isAddr(server)) {
        log_v("Invalid address: could not send PLAY message");
        return;
    }
    // make a message string
    char message[strlen(playername) + 6];
    sprintf(message, "PLAY ");
    strcat(message, playername);

    message_send(server, message);
}

/******************** send_spectateMessage ********************/
/* Caller provides:
 *  server address
 * We do:
 *  make and send a message of the form 'SPECTATE'
 *  exit if invalid server address
 */
void send_spectateMessage(addr_t server)
{
    if(!message_isAddr(server)) {
        log_v("Invalid address: could not send SPECTATE message");
        return;
    }
    char* message = "SPECTATE";

    message_send(server, message);
}

/********************** send_keyMessage ***********************/
/* Caller provides:
 *  server address and char k representing keystroke
 * We do:
 *  make and send a message of the form 'KEY k'
 */
void send_keyMessage(addr_t server, char k)
{
    // make a message string
    char message[6];
    sprintf(message, "KEY %c", k);
    
    message_send(server, message);
}

/************************ handle_input **********************/
/* used with message_loop to send messages to server
 *
 * Caller provides: 
 *  struct clientUser representing user
 * We do:
 *  get char using ncurses and send KEY message to server
 * We return:
 *  true to break loop if invalid argument/server or EOF character typed
 *  false to continue looping
 */
bool handle_input(void* arg)
{
    // get pointer to server
    struct clientUser* user = (struct clientUser*)arg; 
    addr_t* serverp = user->serverp;
    // break loop if address is invalid
    if (serverp == NULL) {
        fprintf(stderr, "handle_input called with arg=NULL\n");
        return true;
    }
    if (!message_isAddr(*serverp)) {
        fprintf(stderr, "handle_input called without a correspondent.\n");
        return true;
    }
    
    // Use ncurses getch to get character from the user
    int ch = getch();
    if (ch == ERR) {
        // EOF case
        return true;
    }

    send_keyMessage(*serverp, ch);

    // continue looping
    return false;
}

/************************ handle_message **********************/
/* used with message_loop to handle messages received from server
 *
 * Caller provides:
 *  struct clientUser arg representing user, server address, message string
 * We do:
 *  parse the message to check if it matches any message key and refresh 
 *  the screen with changes
 * We return:
 *  true if a quit message is received, otherwise false
 */
bool handle_message(void* arg, const addr_t from, const char* message)
{ 
    struct clientUser* user = (struct clientUser*)arg;
    
    if (strncmp(message, "OK ", 3) == 0) {
        handle_okMessage(message, user);   
    } else if (strncmp(message, "GRID ", 5) == 0) {
        handle_gridMessage(message);
    } else if (strncmp(message, "GOLD ", 5) == 0) {
        handle_goldMessage(message, user);
    } else if (strncmp(message, "DISPLAY", 7) == 0) {
        handle_displayMessage(message);
    } else if (strncmp(message, "QUIT ", 5) == 0) {
        handle_quitMessage(message, user);
        return true;  // break loop
    } else if (strncmp(message, "ERROR ", 6) == 0) {
        handle_errorMessage(message, user);
    } else {
        handle_malformedMessage(message);
    }
    refresh();    // update screen with any changes

    return false; // continue looping
}

/********************** handle_okMessage *********************/
/* helper function to handle OK message
 *
 * Caller provides:
 *  message string and pointer to user
 * We do:
 *  update the user's letter with the char received in message
 */
static void handle_okMessage(const char* message, struct clientUser* user)
{
    char letter = message[3];
    user->letter = letter;    // update the player's letter key
}

/********************** handle_gridMessage *********************/
/* helper function to handle GRID message
 *
 * Caller provides:
 *  message string
 * We do:
 *  scan the message to get the grid dimensions
 *  check the size of the user's window and send prompt until it
 *  reaches nrows+1 x ncols + 1
 */
static void handle_gridMessage(const char* message) 
{
    // get the dimensions from the message
    int nrows;
    int ncols;
    char key[4];
    sscanf(message, "%s %d %d", key, &nrows, &ncols);

    // get the dimensions of the window using ncurses
    int curry, currx;
    getmaxyx(stdscr, curry, currx);
    // send prompt until window is large enough
    while (curry < nrows + 1 || currx < ncols + 1) {
        // print message on top line
        mvprintw(0,0, "Please increase window size to play game.\n");
        refresh();
        getmaxyx(stdscr, curry, currx);
    }
    clear();
}

/********************** handle_goldMessage *********************/
/* helper function to handle GOLD message
 *
 * Caller provides:
 *  message string and pointer to user
 * We do:
 *  get the int values from the message and write an appropriate
 *  status message for the user
 *  call display_status with message
 */
static void handle_goldMessage(const char* message, struct clientUser* user)
{
    // scan message and hold int values
    int n, p, r;
    char key[strlen("GOLD ")];
    sscanf(message, "%s %d %d %d", key, &n, &p, &r);

    // write status message
    if (user->isPlayer == false) {
        sprintf(user->status, "Spectator: %d nuggets unclaimed.", r);
    } else {
        sprintf(user->status, "Player %c has %d nuggets. (%d nuggets unclaimed)", user->letter, p, r);
    }

    // add message if user collects gold
    if (n > 0) {
        char goldMessage[strlen("GOLD received: ") + 3];
        sprintf(goldMessage, " GOLD received: %d", n);
        strcat(user->status, goldMessage);
    } else {
        // add message if ERROR message received (invalid keystroke)
        if (user->errorReceived == true) {
            strcat(user->status, " unknown keystroke");
            user->errorReceived = false;
        }
    }
    display_status(user->status);
}

/********************** handle_displayMessage *********************/
/* helper function to handle DISPLAY message
 *
 * Caller provides:
 *  message string
 * We do:
 *  display the grid string from the message
 */
static void handle_displayMessage(const char* message)
{
    const char* string = message + strlen("DISPLAY");
    
    display_grid(string);   // print the grid string
}

/********************** handle_quitMessage *********************/
/* helper function to handle QUIT message
 *
 * Caller provides:
 *  message string and pointer to user struct
 * We do:
 *  exit curses and store quit message in user struct
 */
static void handle_quitMessage(const char* message, struct clientUser* user)
{
    endwin();       // exit curses
    // update message to be printed after exiting
    user->quitMessage = message + strlen("QUIT ");
}

/********************** handle_errorMessage *********************/
/* helper function to handle ERROR message
 *
 * Caller provides:
 *  message string and pointer to user struct
 * We do:
 *  nothing if user is a spectator
 *  tag the user struct that an error message was received
 */
static void handle_errorMessage(const char* message, struct clientUser* user)
{
    // do nothing for spectator
    if (user->isPlayer == false) {
        return;
    }
    user->errorReceived = true;
}

/********************** handle_malformedMessage *********************/
/* helper function to handle malformed message
 *
 * Caller provides:
 *  message string
 * We do:
 *  log the error and proceed
 */
static void handle_malformedMessage(const char* message) 
{
    log_s("Malformed message received: %s", message);
}

/************************** display_status ***************************/
/* Caller provides:
 *  status string
 * We do:
 *  write the status on the top line
 */
static void display_status(char* status)
{
    if (status != NULL) {
        mvprintw(0, 0, "%s ", status);
    }
    clrtoeol();  // remove any leftover characters from previous status
}

/************************ display_grid **************************/
/* Caller provides:
 *  string representing visible grid
 * We do:
 *  print string starting on the second line
 */
static void display_grid(const char* grid)
{
    mvprintw(1, 0, "%s", grid);
}
