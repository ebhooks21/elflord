/**
 * Game.c
 * Author: Eric HOoks
 * Purpose: To implement the Game functions.
 */
#include <stdlib.h>
#include "HEADER/GAME.H"
#include "HEADER/SCREEN.H"
#include "HEADER/GSTATE.H"
#include "HEADER/KEYB.H"
#include "HEADER/STRYSCR.H"
#include "HEADER/TITLESCR.H"
#include "HEADER/GPSCR.H"
#include "HEADER/CHARSCR.H"
#include "HEADER/MAPLO.H"
#include "HEADER/MOUSE.H"
#include "HEADER/CCSCR.H"
#include "HEADER/MSGA.H"
#include "HEADER/SUCESSSR.H"
#include "HEADER/HELPSCR.H"
#include "HEADER/DSCREEN.H"
#include <TIME.H>
#include <dpmi.h>
#include <stdlib.h>

/**
 * Function to start thhe game.
 */
void startGame(Game* g) {
	g->screen = createGameScreen(320, 200);

	//Set the game state
	g->state = TITLE;

	//Preset the map
	g->currMap = NULL;

	//Preset the player
	g->p = NULL;

	//Set the number of messages to 0
	g->msgA.numMsgs = 0;

	//Set the number of ticks to 0
	g->numTicks = 0;

	//Set the frame information
	g->targetFrameRate = 30;
	g->ticksPerFrame = (UCLOCKS_PER_SEC / g->targetFrameRate);

	//Create a seed for random numbers
	srand(time(NULL));

	//Initialize the screen
	initScreen(g->screen);

	//Create the title screen
	(g->screen)->currScreen = initTitleScreen(g->screen);

	//Start the game loop
	startGameLoop(g);
}

/**
 * Function to destroy the game.
 */
void destroyGame(Game* g) {
	if(g->screen != NULL) {
		//Destroy the screen
		destroyScreen(g->screen);
	}

	if(g->currMap != NULL) {
		//Destroy the current map
		destroyMap(g->currMap);
	}

	if(g->p != NULL) {
		//Destory the player
		destroyPlayer(g->p);
	}
}

/**
 * Function to create a screen reference.
 */
Screen* createGameScreen(int width, int height) {
	Screen* s = malloc(sizeof *s);
	s->width = width;
	s->height = height;
	s->background = NULL;
	s->frame = NULL;

	return s;
}

/**
 * Function to define functionality that happens each time the game loop processes.
 */
 void tick(Screen* s, Game* g) {
	g->numTicks++;

	//Check the state and do any functionality that should be applied per that state
	switch(g->state) {
        case GAME_START_NEW:
            //Unload the background and start the game
			destoryTitleScreen((TitleScreen*)s->currScreen);

			//Clear the render count
			s->rCount = 0;

            g->state = STORY_SCREEN;

			//Create a new story screen for rendering
			s->currScreen = initStoryScreen(s); 
            break;

		case INIT:
			//Init the game
			g->p = initPlayer();
			g->state = GAMEPLAY;

			//Delete the previous screen
			destoryStoryScreen(s->currScreen);

			//Initialize the map
			g->currMap = loadMap("START");
			loadMapTextures(g->currMap);

			//Set the player's starting location
			(g->p)->pPos.x = (g->currMap)->pStart.x;
			(g->p)->pPos.y = (g->currMap)->pStart.y;

			//Create a new gameplay screen for rendering
			s->currScreen = initGPScr(s, g->currMap);	
			break;

		case CHARACTER_SCREEN_INIT:
			//Init the character screen
			saveCurrScreen(s);
			s->currScreen = initCharacterScreen(s);

			//Move to the character screen
			g->state = CHARACTER_SCREEN;
			break;

		case GAMEPLAY_SCREEN_RESTORE:
			//Destroy the character screen
			destroyCharacterScreen(s->currScreen);

			//Restore the gameplay screen
			restorePrevScreen(s);

			//Set the gameplay state
			g->state = GAMEPLAY;
			break;

		case EXIT_PROMPT_CLOSE:
			//Destroy the close confirmation screen
			destroyCloseConfirmationScreen(s->currScreen);

			//Restore the gameplay screen
			restorePrevScreen(s);

			//Set the gameplay state
			g->state = GAMEPLAY;
			break;

		case EXIT_PROMPT_INIT:
			//Save the current screen
			saveCurrScreen(s);
			s->currScreen = initCloseConfirmScreen(s);

			g->state = EXIT_PROMPT;
			break;

		case SUCCESS_SCREEN_INIT:
			//Save the current screen
			saveCurrScreen(s);
			s->currScreen = initSuccessScreen(s);

			g->state = SUCCESS_SCREEN;
			break;

		case HELP_SCREEN_INIT:
			//Save the current screen
			saveCurrScreen(s);
			s->currScreen = initHelpScreen(s);

			g->state = HELP_SCREEN;
			break;

		case HELP_SCREEN_CLOSE:
			//Destroy the help screen
			destroyHelpScreen(s->currScreen);

			//Restore the gameplay screen
			restorePrevScreen(s);

			//Set the gameplay state
			g->state = GAMEPLAY;
			break;

		case DEATH_SCREEN_INIT:
			//Save the current screen
			saveCurrScreen(s);
			s->currScreen = initDeathScreen(s);

			g->state = DEATH_SCREEN;
			break;

		case GAMEPLAY:
			if(g->numTicks >= 50) {
				//Perform entity actions
				performEntityActions(g->currMap, g, g->p);

				g->numTicks = 0;
			}

			if((g->numTicks % 5) == 0) {
				//Perform entity movement
				performEntityMovements(g->currMap, g, g->p);
			}
			break;

        default:
            break;
    }
 }

/**
 * Function to start the game loop.
 */
void startGameLoop(Game* g) {
	int running = 1;

	//Track the frame times
	uclock_t nextFrameTime = uclock() + g->ticksPerFrame;
	uclock_t currFrametime = 0;

	do {
		//Check for keyboard input
		processKeyInput(g);

		//Check mouse input
		processMouseInput((g->screen)->m, g, g->screen);

		//Process the tick, which runs each game loop
		tick(g->screen, g);

		//Render the game screen
		render(g->screen, g);	

		//Wait out the rest of the frame time
		while(uclock() < nextFrameTime) {
			//Allow CPU time slicing for DOSBox(this does nothing on real hardware)
			__dpmi_yield();
		}

		//Calculate the next frame time
		nextFrameTime += g->ticksPerFrame;

		//Check to see if we behind on the frame time
		currFrametime = uclock();

		if(currFrametime > nextFrameTime) {
			nextFrameTime = currFrametime + g->ticksPerFrame;
		}
	} while(g->state != EXIT_GAME);
}
