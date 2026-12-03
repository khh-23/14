//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9

#define MAX_NODE        50
  
#define SMMNODE_TYPE_LECTURE        0
#define SMMNODE_TYPE_RESTAURANT     1 
#define SMMNODE_TYPE_LABORATORY     2
#define SMMNODE_TYPE_HOME           3 
#define SMMNODE_TYPE_GOTOLAB        4
#define SMMNODE_TYPE_FOODCHANCE     5 
#define SMMNODE_TYPE_FESTIVAL       6

#define SMMNODE_GRADE_APLUS         0
#define SMMNODE_GRADE_AZERO         1
#define SMMNODE_GRADE_AMINU         2
#define SMMNODE_GRADE_BPLUS         3
#define SMMNODE_GRADE_BZERO         4
#define SMMNODE_GRADE_BMINU         5
#define SMMNODE_GRADE_CPLUS         6   
#define SMMNODE_GRADE_CZERO         7
#define SMMNODE_GRADE_CMINU         8


static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};


typedef struct {
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;  
} smmObj_nodeGrade_t;


// 플레이어 정보 구조체
typedef struct {
    char name[MAX_CHARNAME];    // 플레이어 이름
    int pos;                    // 현재 위치
    int credit;                 // 누적 학점
    int energy;                 // 현재 에너지
    int experiment;             // 실험중 여부
    int expThreshold;           // 실험 성공 기준값
    int graduated;              // 졸업 여부
} smmObj_player_t;


// 플레이어 생성
void* smmObj_genPlayer(char* name, int initEnergy)
{
    smmObj_player_t* ptr = malloc(sizeof(smmObj_player_t));

    if (ptr == NULL)
        return NULL;

    strcpy(ptr->name, name);
    ptr->pos = 0;
    ptr->credit = 0;
    ptr->energy = initEnergy;
    ptr->experiment = 0;
    ptr->expThreshold = 0;
    ptr->graduated = 0;

    return ptr;
}


// 플레이어 정보 가져오기
char* smmObj_getPlayerName(void* ptr)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    return p->name;
}

int smmObj_getPlayerPos(void* ptr)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    return p->pos;
}

int smmObj_getPlayerCredit(void* ptr)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    return p->credit;
}

int smmObj_getPlayerEnergy(void* ptr)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    return p->energy;
}

int smmObj_getPlayerExperiment(void* ptr)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    return p->experiment;
}

int smmObj_getPlayerExpThreshold(void* ptr)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    return p->expThreshold;
}

int smmObj_getPlayerGraduated(void* ptr)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    return p->graduated;
}


// 플레이어 정보 변경하기
void smmObj_setPlayerPos(void* ptr, int value)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    p->pos = value;
}

void smmObj_setPlayerCredit(void* ptr, int value)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    p->credit = value;
}

void smmObj_setPlayerEnergy(void* ptr, int value)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    p->energy = value;
}

void smmObj_setPlayerExperiment(void* ptr, int value)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    p->experiment = value;
}

void smmObj_setPlayerExpThreshold(void* ptr, int value)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    p->expThreshold = value;
}

void smmObj_setPlayerGraduated(void* ptr, int value)
{
    smmObj_player_t* p = (smmObj_player_t*)ptr;
    p->graduated = value;
}



#if 0
smmObj_node_t smmObj_boardNode[MAX_NODE];
static int board_nr=0;
#endif

//object generation
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade)
{
    smmObj_nodeGrade_t* ptr = malloc(sizeof(smmObj_nodeGrade_t));
    if (ptr == NULL)
    return NULL;

    strcpy(&ptr->name[0], name);
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade; 

    return ptr;
}

//member retrieving
char* smmObj_getNodeGradeName(void *ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return &oPtr->name[0];
}

int smmObj_getNodeGradeType(void *ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->type;
}

int smmObj_getNodeGradeCredit(void *ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->credit;
}

int smmObj_getNodeGradeEnerg(void *ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->energy;
}

int smmObj_getNodeGradeGrade(void *ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->grade;
}



//element to string
char* smmObj_getNodeName(int type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(int grade)
{
    return smmGradeName[grade];
}

