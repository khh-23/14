//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestConfig.txt"
#define FESTFILEPATH_FALLBACK "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;

static void** cur_player;

//function prototypes
void printGrades(int player);
int findGrade(int player, char* lectureName);
void generatePlayers(int n, int initEnergy);
void printPlayerStatus(void);
void goForward(int player, int step);
void actionNode(int player);
#if 0
static int player_credit[MAX_PLAYER];
#endif

static void discardLine(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

static void stripUtf8Bom(char* text)
{
    unsigned char* bytes = (unsigned char*)text;
    if (strlen(text) >= 3 &&
        bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF)
        memmove(text, text + 3, strlen(text + 3) + 1);
}

static int readInteger(const char* prompt, int* value)
{
    int ch;
    printf("%s", prompt);
    if (scanf("%d", value) != 1)
    {
        discardLine();
        return 0;
    }
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
        if (!isspace((unsigned char)ch))
        {
            discardLine();
            return 0;
        }
    }
    return 1;
}

static void releaseGameData(void)
{
    int i;
    if (cur_player == NULL)
        return;

    for (i = 0; i < player_nr; i++)
    {
        free(cur_player[i]);
        cur_player[i] = NULL;
    }
    free(cur_player);
    cur_player = NULL;
}




int rolldie(int player)
{
    int c;

    printf("Press any key to roll a die (press g to see grade): ");

    c = getchar();

    // 입력하고 남은 문자 제거
    if (c != '\n' && c != EOF)
        discardLine();

    if (c == 'g')
        printGrades(player);

    return (rand() % MAX_DIE + 1);
}



//해당 플레이어가 수강한 강의의 이름, 학점, 성적 출력
void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    void* gradePtr;

    printf("---- %s's lecture history ----\n", smmObj_getPlayerName(cur_player[player]));
    if (len == 0)
        printf("  (no lecture taken yet)\n");

    for (i = 0; i < len; i++)
    {
        gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %s : credit %i, grade %s\n",
               smmObj_getNodeGradeName(gradePtr),
               smmObj_getNodeGradeCredit(gradePtr),
               smmObj_getGradeName(smmObj_getNodeGradeGrade(gradePtr)));
    }
}


//이미 수강한 강의인지 수강 이력에서 검색 (1:수강한 적 있음, 0:없음)
int findGrade(int player, char* lectureName)
{
    int i;
    void* gradePtr;

    for (i = 0; i < smmdb_len(LISTNO_OFFSET_GRADE + player); i++)
    {
        gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getNodeGradeName(gradePtr), lectureName) == 0)
            return 1;
    }
    return 0;
}

static double getGradePoint(int grade)
{
    static const double gradePoints[MAX_GRADE] = {
        4.3, 4.0, 3.7, 3.4, 3.1, 2.8, 2.5, 2.2, 1.9
    };
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0;
    return gradePoints[grade];
}

static double calculateAverageGrade(int player)
{
    int i;
    int totalCredit = 0;
    double weightedPoints = 0.0;

    for (i = 0; i < smmdb_len(LISTNO_OFFSET_GRADE + player); i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getNodeGradeCredit(gradePtr);
        weightedPoints += getGradePoint(smmObj_getNodeGradeGrade(gradePtr)) * credit;
        totalCredit += credit;
    }
    return totalCredit > 0 ? weightedPoints / totalCredit : 0.0;
}



void generatePlayers(int n, int initEnergy)
{
    int i;
    char name[MAX_CHARNAME];

    for (i = 0; i < n; i++)
    {
        printf("Input player %i name : ", i);
        if (scanf("%199s", name) != 1)
        {
            printf("[ERROR] failed to read player name\n");
            exit(1);
        }
        discardLine();

        cur_player[i] = smmObj_genPlayer(name, initEnergy);

        if (cur_player[i] == NULL)
        {
            printf("[ERROR] failed to allocate memory for player\n");
            exit(1);
        }
    }
}




void printPlayerStatus(void)
{
    int i;
    int pos;
    int experiment;

    printf("\n\n========================== PLAYER STATUS ==========================\n");

    for (i = 0; i < player_nr; i++)
    {
        pos = smmObj_getPlayerPos(cur_player[i]);
        experiment = smmObj_getPlayerExperiment(cur_player[i]);

        printf("%s at %i.%s%s, credit: %i, energy: %i\n",
               smmObj_getPlayerName(cur_player[i]),
               pos,
               smmObj_getNodeGradeName(smmdb_getData(LISTNO_NODE, pos)),
               experiment ? "(exp.)" : "",
               smmObj_getPlayerCredit(cur_player[i]),
               smmObj_getPlayerEnergy(cur_player[i]));
    }

    printf("========================== PLAYER STATUS ==========================\n\n");
}



void goForward(int player, int step)
{
    int i;
    int pos;
    int pathLength = 1;
    int path[MAX_DIE + 1];
    int homeEnergyCharged = 0;
    int passedHome = 0;
    void* nodePtr;

    pos = smmObj_getPlayerPos(cur_player[player]);
    path[0] = pos;

    for (i = 0; i < step; i++)
    {
        pos = (smmObj_getPlayerPos(cur_player[player]) + 1) % board_nr;
        smmObj_setPlayerPos(cur_player[player], pos);

        nodePtr = smmdb_getData(LISTNO_NODE, pos);
        path[pathLength++] = pos;

        if (smmObj_getNodeGradeType(nodePtr) == SMMNODE_TYPE_HOME)
        {
            passedHome = 1;
            smmObj_setPlayerEnergy(cur_player[player],
                smmObj_getPlayerEnergy(cur_player[player]) +
                smmObj_getNodeGradeEnerg(nodePtr));
            homeEnergyCharged += smmObj_getNodeGradeEnerg(nodePtr);

            if (smmObj_getPlayerCredit(cur_player[player]) >= GRADUATE_CREDIT)
            {
                smmObj_setPlayerGraduated(cur_player[player], 1);
                break;
            }
        }
    }

    printf("  Movement path: ");
    for (i = 0; i < pathLength; i++)
    {
        nodePtr = smmdb_getData(LISTNO_NODE, path[i]);
        printf("%s%03d(%s)", i == 0 ? "" : " -> ", path[i],
               smmObj_getNodeGradeName(nodePtr));
    }
    printf("\n");

    if (passedHome)
        printf("   -> returned to HOME! energy charged by %i (total : %i)\n",
               homeEnergyCharged,
               smmObj_getPlayerEnergy(cur_player[player]));
}




// Perform the action for the node where the player stopped.
void actionNode(int player)
{
    void* nodePtr = smmdb_getData(LISTNO_NODE, smmObj_getPlayerPos(cur_player[player]));
    int type = smmObj_getNodeGradeType(nodePtr);
    char* name = smmObj_getNodeGradeName(nodePtr);
    int credit = smmObj_getNodeGradeCredit(nodePtr);
    int energy = smmObj_getNodeGradeEnerg(nodePtr);
    void* cardPtr;
    int grade, die, i, key;
    char choice[MAX_CHARNAME];
    char answer[MAX_CHARNAME];

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
            if (findGrade(player, name))
            {
                printf("   -> %s has already taken the lecture %s!!\n",
                       smmObj_getPlayerName(cur_player[player]), name);
                break;
            }

            do
            {
                int choiceIndex;

                printf("   -> Lecture %s (credit:%i, energy:%i) starts! enter join or drop: ",
                       name, credit, energy);
                if (scanf("%199s", choice) != 1)
                {
                    choice[0] = '\0';
                    strcpy(choice, "drop");
                    break;
                }
                discardLine();

                for (choiceIndex = 0; choice[choiceIndex] != '\0'; choiceIndex++)
                    choice[choiceIndex] = (char)tolower((unsigned char)choice[choiceIndex]);

                if (strcmp(choice, "join") != 0 && strcmp(choice, "drop") != 0)
                    printf("   -> Invalid choice. Please enter join or drop.\n");
            }
            while (strcmp(choice, "join") != 0 && strcmp(choice, "drop") != 0);

            if (strcmp(choice, "drop") == 0)
            {
                printf("   -> %s drops the lecture %s\n",
                       smmObj_getPlayerName(cur_player[player]), name);
                break;
            }
            if (smmObj_getPlayerEnergy(cur_player[player]) < energy)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                       smmObj_getPlayerName(cur_player[player]), name,
                       smmObj_getPlayerEnergy(cur_player[player]), energy);
                break;
            }

            grade = rand() % MAX_GRADE;
            cardPtr = smmObj_genNodeGradeObj(name, type, credit, energy, grade);
            if (cardPtr == NULL ||
                smmdb_addTail(LISTNO_OFFSET_GRADE + player, cardPtr) != 0)
            {
                free(cardPtr);
                printf("[ERROR] failed to save lecture history\n");
                break;
            }
            smmObj_setPlayerCredit(cur_player[player],
                smmObj_getPlayerCredit(cur_player[player]) + credit);
            smmObj_setPlayerEnergy(cur_player[player],
                smmObj_getPlayerEnergy(cur_player[player]) - energy);
            printf("   -> %s successfully takes the lecture %s with grade %s (average : %.6f), remained energy : %i)\n",
                   smmObj_getPlayerName(cur_player[player]), name,
                   smmObj_getGradeName(grade), calculateAverageGrade(player),
                   smmObj_getPlayerEnergy(cur_player[player]));
            break;

        case SMMNODE_TYPE_RESTAURANT:
            smmObj_setPlayerEnergy(cur_player[player],
                smmObj_getPlayerEnergy(cur_player[player]) + energy);
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, smmObj_getPlayerEnergy(cur_player[player]));
            break;

        case SMMNODE_TYPE_LABORATORY:
            if (!smmObj_getPlayerExperiment(cur_player[player]))
            {
                printf("   -> This is not experiment time. You can go through this lab.\n");
                break;
            }
            printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n",
                   smmObj_getPlayerExpThreshold(cur_player[player]));
            smmObj_setPlayerEnergy(cur_player[player],
                smmObj_getPlayerEnergy(cur_player[player]) - energy);
            die = rolldie(player);
            printf("   -> Experiment result : %i, ", die);
            if (die >= smmObj_getPlayerExpThreshold(cur_player[player]))
            {
                smmObj_setPlayerExperiment(cur_player[player], 0);
                printf("success! %s passed the experiment.\n",
                       smmObj_getPlayerName(cur_player[player]));
            }
            else
            {
                printf("fail T_T. %s needs more experiment......\n",
                       smmObj_getPlayerName(cur_player[player]));
            }
            break;

        case SMMNODE_TYPE_GOTOLAB:
            for (i = 0; i < board_nr; i++)
            {
                if (smmObj_getNodeGradeType(smmdb_getData(LISTNO_NODE, i)) ==
                    SMMNODE_TYPE_LABORATORY)
                {
                    smmObj_setPlayerExperiment(cur_player[player], 1);
                    smmObj_setPlayerExpThreshold(cur_player[player],
                        rand() % MAX_DIE + 1);
                    smmObj_setPlayerPos(cur_player[player], i);
                    break;
                }
            }
            if (i < board_nr)
                printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n",
                       smmObj_getPlayerName(cur_player[player]));
            else
                printf("   -> No laboratory is configured on the board.\n");
            break;

        case SMMNODE_TYPE_FOODCHANCE:
            if (food_nr <= 0)
            {
                printf("   -> No food cards are configured.\n");
                break;
            }
            printf("   -> %s gets a food chance! press any key to pick a food card: ",
                   smmObj_getPlayerName(cur_player[player]));
            key = getchar();
            if (key != '\n' && key != EOF)
                discardLine();
            cardPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            smmObj_setPlayerEnergy(cur_player[player],
                smmObj_getPlayerEnergy(cur_player[player]) +
                smmObj_getNodeGradeEnerg(cardPtr));
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   smmObj_getPlayerName(cur_player[player]),
                   smmObj_getNodeGradeName(cardPtr),
                   smmObj_getNodeGradeEnerg(cardPtr),
                   smmObj_getPlayerEnergy(cur_player[player]));
            break;

        case SMMNODE_TYPE_FESTIVAL:
            if (festival_nr <= 0)
            {
                printf("   -> No festival cards are configured.\n");
                break;
            }
            cardPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> Festival mission: %s\n",
                   smmObj_getNodeGradeName(cardPtr));
            printf("   -> Complete the mission and enter your answer: ");
            if (scanf(" %199[^\n]", answer) == 1)
            {
                discardLine();
                printf("   -> Your answer: %s\n", answer);
            }
            else
            {
                answer[0] = '\0';
                discardLine();
            }
            break;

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
    int configError = 0;
    int turn = 0; //현재 턴인 플레이어 번호
    int winner = -1; //졸업한 플레이어 번호 (-1이면 아직 없음)
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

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
    while (1)
    {
        int fields = fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy);
        void* nodePtr;
        if (fields == EOF)
            break;
        if (fields != 4 || type < 0 || type >= MAX_NODETYPE || credit < 0 || energy < 0)
        {
            printf("[ERROR] invalid board configuration at node %i\n", board_nr);
            configError = 1;
            break;
        }
        //store the parameter set
        nodePtr = smmObj_genNodeGradeObj(name, type, credit, energy, 0);
        if (nodePtr == NULL || smmdb_addTail(LISTNO_NODE, nodePtr) != 0)
        {
            free(nodePtr);
            configError = 1;
            break;
        }

        printf(" => %i. %s (%s), credit:%i, energy:%i\n",
               board_nr, name, smmObj_getNodeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);


    if (configError || board_nr == 0)
    {
        printf("[ERROR] no board node is read. check %s\n", BOARDFILEPATH);
        releaseGameData();
        return -1;
    }

    if (smmObj_getNodeGradeType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[ERROR] the first board node must be home. check %s\n", BOARDFILEPATH);
        releaseGameData();
        return -1;
    }
    
    

    //2. food card config 
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        releaseGameData();
        return -1;
    }
    
    printf("\n\nReading food card component......\n");
    while (1)
    {
        int fields = fscanf(fp, "%199s %d", name, &energy);
        void* card;
        if (fields == EOF)
            break;
        if (fields != 2)
        {
            printf("[ERROR] invalid food card configuration\n");
            configError = 1;
            break;
        }
        if (food_nr == 0)
            stripUtf8Bom(name);
        //store the parameter set
        card = smmObj_genNodeGradeObj(name, 0, 0, energy, 0);
        if (card == NULL || smmdb_addTail(LISTNO_FOODCARD, card) != 0)
        {
            free(card);
            configError = 1;
            break;
        }
        printf(" => %i. %s, charge:%i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    if (configError)
    {
        releaseGameData();
        return -1;
    }
    printf("Total number of food cards : %i\n", food_nr);
    
    
    
    //3. festival card config 
    fp = fopen(FESTFILEPATH, "r");
    if (fp == NULL)
        fp = fopen(FESTFILEPATH_FALLBACK, "r");
    if (fp == NULL)
    {
        printf("[ERROR] failed to open %s or %s. Both files should be in the same directory of SMMarble.exe.\n",
               FESTFILEPATH, FESTFILEPATH_FALLBACK);
        releaseGameData();
        return -1;
    }
    
    printf("\n\nReading festival card component......\n");
    while (1)
    {
        int fields = fscanf(fp, "%199s", name);
        void* card;
        if (fields == EOF)
            break;
        if (fields != 1)
        {
            printf("[ERROR] invalid festival card configuration\n");
            configError = 1;
            break;
        }
        if (festival_nr == 0)
            stripUtf8Bom(name);
        //store the parameter set
        card = smmObj_genNodeGradeObj(name, 0, 0, 0, 0);
        if (card == NULL || smmdb_addTail(LISTNO_FESTCARD, card) != 0)
        {
            free(card);
            configError = 1;
            break;
        }
        printf(" => %i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    if (configError)
    {
        releaseGameData();
        return -1;
    }
    printf("Total number of festival cards : %i\n", festival_nr);

    printf("\n=======================================================================\n");
    printf("-----------------------------------------------------------------------\n");
    printf("                Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n",
           GRADUATE_CREDIT);
    printf("-----------------------------------------------------------------------\n");
    printf("=======================================================================\n\n");
   
    
    //2. Player configuration ---------------------------------------------------------------------------------
    
     do
    {
        //input player number to player_nr
        if (!readInteger("Input No. of players (1 ~ 10) : ", &player_nr))
            player_nr = 0;
        if (player_nr <= 0 || player_nr > MAX_PLAYER)
            printf("Please enter a player number from 1 to %i.\n", MAX_PLAYER);
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    cur_player = calloc((size_t)player_nr, sizeof(*cur_player));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate memory for players\n");
        player_nr = 0;
        releaseGameData();
        return -1;
    }
    generatePlayers(player_nr, smmObj_getNodeGradeEnerg(smmdb_getData(LISTNO_NODE, 0))); //초기 에너지 = 집 노드의 보충 에너지
    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
     while (winner < 0) //is anybody graduated?
    {
        int die_result;
        //4-1. Show all players' status before the current player's turn.
        printPlayerStatus();
        printf("This is %s's turn :::: ", smmObj_getPlayerName(cur_player[turn]));
        
        //4-2. die rolling (if not in experiment)
        if (smmObj_getPlayerExperiment(cur_player[turn]) == 0)
        {
            die_result = rolldie(turn);
            printf("\n--> result : %i\n", die_result);
            
            //4-3. go forward
            goForward(turn, die_result);
        }
        else
            printf("\n");

        //졸업했으면 즉시 게임 종료
        if (smmObj_getPlayerGraduated(cur_player[turn]))
        {
            winner = turn;
            break;
        }
       
		//4-4. take action at the destination node of the board
        actionNode(turn);


         //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //게임 종료 : 졸업한 플레이어의 수강 이력 출력
    printf("\n*** %s graduated! Game over ***\n", smmObj_getPlayerName(cur_player[winner]));
    printGrades(winner);
    printf("Graduation GPA (credit-weighted): %.2f / 4.3\n",
           calculateAverageGrade(winner));

    releaseGameData();
    
    return 0;
}
