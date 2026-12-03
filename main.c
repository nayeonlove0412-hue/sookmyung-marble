//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player
typedef struct {
    char name[MAX_CHARNAME];
    int position;       //index of the board node
    int energy;         //current energy (can be negative by experiments)
    int credit;         //accumulated credit
    int experimenting;  //1 - in experiment, 0 - otherwise
    int expThreshold;   //minimum die result to finish the experiment
    int graduated;      //1 - moved to home with enough credit, 0 - otherwise
} player_t;

static player_t* players;   //allocated for player_nr players in main
static int player_nr;


//function prototypes
void generatePlayers(int n, int initEnergy); //generate a new player
void goForward(int player, int step); //make player go "step" steps on the board
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player); //print all the grade history of the player
int isGraduated(void); //check if any player is graduated




//discard the rest of the input line
static void clearInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}


//print a message and read one line, returning its first character ('\n' for an empty line, EOF at the end of input)
static int readKey(const char* message)
{
    int c;

    printf("%s", message);
    c = getchar();
    if (c != '\n' && c != EOF)
        clearInput();

    return c;
}


//find the first board node of the type (-1 if there is none)
static int findNode(smmNode_e type)
{
    int i;

    for (i=0;i<board_nr;i++)
    {
        if (smmObj_getType(smmdb_getData(LISTNO_NODE, i)) == type)
            return i;
    }

    return -1;
}


//change the player's energy and print the result
static void addEnergy(int player, int amount)
{
    players[player].energy += amount;
    printf("  energy %+i (current energy : %i)\n", amount, players[player].energy);
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0;i<n;i++)
    {
        printf("Input player %i's name: ", i);
        if (scanf("%199s", players[i].name) != 1)
            snprintf(players[i].name, MAX_CHARNAME, "player%i", i);
        clearInput();
        players[i].position = 0;
        players[i].energy = initEnergy;
        players[i].credit = 0;
        players[i].experimenting = 0;
        players[i].expThreshold = 0;
        players[i].graduated = 0;
    }
}


void printPlayerStatus(void)
{
    int i;

    printf("\n------------------ player status ------------------\n");
    for (i=0;i<player_nr;i++)
    {
        void* node = smmdb_getData(LISTNO_NODE, players[i].position);
        printf("%s : at %i.%s (%s), credit %i, energy %i", players[i].name, players[i].position,
               smmObj_getName(node), smmObj_getNodeName(smmObj_getType(node)),
               players[i].credit, players[i].energy);
        if (players[i].experimenting)
            printf(", experiment : yes (needs %i or more)\n", players[i].expThreshold);
        else
            printf(", experiment : no\n");
    }
    printf("---------------------------------------------------\n");
}


void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i=0;i<len;i++)
    {
        void* grade = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getName(grade), lectureName) == 0)
            return grade;
    }

    return NULL;
}


//average weighted by credit (0 if there is no grade)
float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int creditSum = 0;
    float scoreSum = 0;

    for (i=0;i<len;i++)
    {
        void* grade = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        creditSum += smmObj_getCredit(grade);
        scoreSum += smmObj_getCredit(grade) * smmObj_getGradeScore(smmObj_getGrade(grade));
    }

    if (creditSum == 0)
        return 0;

    return scoreSum / creditSum;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n  == %s's grades ==\n", players[player].name);
    for (i=0;i<len;i++)
    {
        void* grade = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %s : credit %i, %s\n", smmObj_getName(grade), smmObj_getCredit(grade),
               smmObj_getGradeName(smmObj_getGrade(grade)));
    }
    printf("  total credit : %i, average : %.2f\n\n", players[player].credit, calcAverageGrade(player));
}


//return value : 1 - a player has graduated (see goForward), 0 - otherwise
int isGraduated(void)
{
    int i;

    for (i=0;i<player_nr;i++)
    {
        if (players[i].graduated)
            return 1;
    }

    return 0;
}


//print the graduated player and the player's lectures
static void printResult(void)
{
    int i;

    printf("\n==================== game over ====================\n");
    for (i=0;i<player_nr;i++)
    {
        if (players[i].graduated)
        {
            printf("%s graduated! (credit %i)\n", players[i].name, players[i].credit);
            printGrades(i);
        }
    }
}


//return value : random grade (SMMGRADE_MAX - failed to store the grade)
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand()%SMMGRADE_MAX);

    if (smmdb_addTail(LISTNO_OFFSET_GRADE + player, smmObj_genGrade(lectureName, credit, grade)) != 0)
        return SMMGRADE_MAX;

    players[player].credit += credit;

    return grade;
}


void goForward(int player, int step)
{
    int i;

    for (i=0;i<step;i++)
    {
        void* node;

        players[player].position = (players[player].position + 1)%board_nr; //back to 0 after the last node
        node = smmdb_getData(LISTNO_NODE, players[player].position);
        printf("  -> %i.%s (%s)\n", players[player].position,
               smmObj_getName(node), smmObj_getNodeName(smmObj_getType(node)));

        //home gives energy at the moment of passing (including arrival)
        if (smmObj_getType(node) == SMMNODE_TYPE_HOME)
        {
            addEnergy(player, smmObj_getEnergy(node));

            //graduate immediately at home, without moving the remaining steps
            if (players[player].credit >= GRADUATE_CREDIT)
            {
                players[player].graduated = 1;
                return;
            }
        }
    }
}


//return value : die result (0 - quit the game)
int rolldie(int player)
{
    int c;
    int result;

    printf("%s's turn. ", players[player].name);
    while ((c = readKey("Press Enter to roll a die (g to see grade, q to quit): ")) == 'g')
        printGrades(player);

    if (c == 'q' || c == EOF)
        return 0;

    result = rand()%MAX_DIE + 1;
    printf("%s rolled %i\n", players[player].name, result);

    return result;
}


//try the experiment at the laboratory with the die result
static void tryExperiment(int player, int die)
{
    void* lab = smmdb_getData(LISTNO_NODE, players[player].position);

    addEnergy(player, -smmObj_getEnergy(lab)); //energy can be negative

    if (die >= players[player].expThreshold)
    {
        players[player].experimenting = 0;
        printf("  Experiment succeeded! (%i >= %i)\n", die, players[player].expThreshold);
    }
    else
    {
        printf("  Experiment failed. (%i < %i) Stay in the laboratory.\n", die, players[player].expThreshold);
    }
}


//lecture node : take or drop the lecture
static void actionLecture(int player, void* node)
{
    int c;
    smmGrade_e grade;

    printf("  lecture %s (credit %i, energy %i)\n", smmObj_getName(node), smmObj_getCredit(node), smmObj_getEnergy(node));

    if (findGrade(player, smmObj_getName(node)) != NULL)
    {
        printf("  You have already taken this lecture.\n");
        return;
    }
    if (players[player].energy < smmObj_getEnergy(node))
    {
        printf("  Not enough energy to take this lecture. (current energy : %i)\n", players[player].energy);
        return;
    }

    do
    {
        c = readKey("  Take or drop this lecture? (t/d): ");
    }
    while (c != 't' && c != 'd' && c != EOF);

    if (c != 't')
    {
        printf("  Dropped the lecture.\n");
        return;
    }

    grade = takeLecture(player, smmObj_getName(node), smmObj_getCredit(node));
    if (grade == SMMGRADE_MAX)
        return;

    printf("  Took the lecture : grade %s (total credit : %i, average : %.2f)\n",
           smmObj_getGradeName(grade), players[player].credit, calcAverageGrade(player));
    addEnergy(player, -smmObj_getEnergy(node));
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* node = smmdb_getData(LISTNO_NODE, players[player].position);
    void* card;

    switch(smmObj_getType(node))
    {
        case SMMNODE_TYPE_LECTURE:
            actionLecture(player, node);
            break;

        case SMMNODE_TYPE_RESTAURANT:
            addEnergy(player, smmObj_getEnergy(node));
            break;

        case SMMNODE_TYPE_EXPERIMENT:
            players[player].experimenting = 1;
            players[player].expThreshold = rand()%MAX_DIE + 1;
            players[player].position = findNode(SMMNODE_TYPE_LABORATORY);
            printf("  Experiment starts! Move to %i.%s (needs %i or more to finish)\n", players[player].position,
                   smmObj_getName(smmdb_getData(LISTNO_NODE, players[player].position)), players[player].expThreshold);
            break;

        case SMMNODE_TYPE_FOODCHANCE:
            card = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            printf("  Food card : %s\n", smmObj_getName(card));
            addEnergy(player, smmObj_getEnergy(card));
            break;

        case SMMNODE_TYPE_FESTIVAL:
            card = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf("  Festival card : %s\n", smmObj_getName(card));
            readKey("  Press Enter after the mission: ");
            break;

        //laboratory : nothing happens unless the player is in experiment (see tryExperiment)
        //home : energy is given in goForward
        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int homeNode;
    int turn = 0;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand(time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        if (type < 0 || type >= SMMNODE_TYPE_MAX)
        {
            printf("[ERROR] invalid node type %i (%s)\n", type, name);
            fclose(fp);
            return -1;
        }
        if (smmdb_addTail(LISTNO_NODE, smmObj_genNode(name, (smmNode_e)type, credit, energy)) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf("  %i.%s (%s), credit %i, energy %i\n", board_nr, name, smmObj_getNodeName((smmNode_e)type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    homeNode = findNode(SMMNODE_TYPE_HOME);
    if (homeNode < 0)
    {
        printf("[ERROR] there is no home node in %s\n", BOARDFILEPATH);
        return -1;
    }
    if (findNode(SMMNODE_TYPE_EXPERIMENT) >= 0 && findNode(SMMNODE_TYPE_LABORATORY) < 0)
    {
        printf("[ERROR] there is no laboratory node in %s\n", BOARDFILEPATH);
        return -1;
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        if (smmdb_addTail(LISTNO_FOODCARD, smmObj_genFood(name, energy)) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf("  %i.%s, energy %i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);
    if (food_nr == 0)
    {
        printf("[ERROR] there is no food card in %s\n", FOODFILEPATH);
        return -1;
    }



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set
        if (smmdb_addTail(LISTNO_FESTCARD, smmObj_genFestival(name)) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf("  %i.%s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);
    if (festival_nr == 0)
    {
        printf("[ERROR] there is no festival card in %s\n", FESTFILEPATH);
        return -1;
    }



    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\nInput the number of players (1~%i): ", MAX_PLAYER);
        if (scanf("%i", &player_nr) != 1)
            player_nr = 0;
        clearInput();
        if (feof(stdin))
            return 0;
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    players = (player_t*)calloc(player_nr, sizeof(player_t));
    if (players == NULL)
    {
        printf("[ERROR] failed to allocate memory for %i players\n", player_nr);
        return -1;
    }
    generatePlayers(player_nr, smmObj_getEnergy(smmdb_getData(LISTNO_NODE, homeNode)));

    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        //4-2. die rolling
        die_result = rolldie(turn);
        if (die_result == 0)
            break;

        if (players[turn].experimenting)
        {
            //the die is used for the experiment, not for moving
            tryExperiment(turn, die_result);
        }
        else
        {
            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board
            actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1)%player_nr;
    }

    //4. print the result (not printed when the game is quit)
    if (isGraduated())
        printResult();

    free(players);
    players = NULL;

    return 0;
}
