//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

#define MAX_NODETYPE    7
#define MAX_GRADE       9

#define SMMOBJ_NODE     0
#define SMMOBJ_FOOD     1
#define SMMOBJ_FEST     2
#define SMMOBJ_GRADE    3



/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
#define SMMNODE_TYPE_LECTURE        0
#define SMMNODE_TYPE_RESTAURANT     1
#define SMMNODE_TYPE_LABORATORY     2
#define SMMNODE_TYPE_HOME           3
#define SMMNODE_TYPE_GOTOLAB        4
#define SMMNODE_TYPE_FOODCHANCE     5
#define SMMNODE_TYPE_FESTIVAL       6



/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/



//object generation
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade);


//member retrieving
char* smmObj_getNodeGradeName(void* ptr);
int smmObj_getNodeGradeType(void* ptr);
int smmObj_getNodeGradeCredit(void* ptr);
int smmObj_getNodeGradeEnerg(void* ptr);
int smmObj_getNodeGradeGrade(void* ptr);


//element to string
char* smmObj_getNodeName(int type);
char* smmObj_getGradeName(int grade);


// player generation
void* smmObj_genPlayer(char* name, int initEnergy);

// player information retrieving
char* smmObj_getPlayerName(void* ptr);
int smmObj_getPlayerPos(void* ptr);
int smmObj_getPlayerCredit(void* ptr);
int smmObj_getPlayerEnergy(void* ptr);
int smmObj_getPlayerExperiment(void* ptr);
int smmObj_getPlayerExpThreshold(void* ptr);
int smmObj_getPlayerGraduated(void* ptr);

// player information setting
void smmObj_setPlayerPos(void* ptr, int value);
void smmObj_setPlayerCredit(void* ptr, int value);
void smmObj_setPlayerEnergy(void* ptr, int value);
void smmObj_setPlayerExperiment(void* ptr, int value);
void smmObj_setPlayerExpThreshold(void* ptr, int value);
void smmObj_setPlayerGraduated(void* ptr, int value);



#endif /* smm_object_h */