//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

//common object for node, food card, festival card and grade (unused members are 0)
typedef struct {
    char name[MAX_CHARNAME];
    smmNode_e type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;

//node type names (same order as smmNode_e)
static char* smmNodeName[SMMNODE_TYPE_MAX] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "foodChance",
    "festival"
};

//grade names and scores (same order as smmGrade_e)
static char* smmGradeName[SMMGRADE_MAX] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

static float smmGradeScore[SMMGRADE_MAX] = {
    4.3f, 4.0f, 3.7f, 3.3f, 3.0f, 2.7f, 2.3f, 2.0f, 1.7f
};


//allocate an object with a name, setting all other members to 0
static smmObject_t* genObject(char* name)
{
    smmObject_t* ptr = (smmObject_t*)calloc(1, sizeof(smmObject_t));

    if (ptr != NULL)
        strncpy(ptr->name, name, MAX_CHARNAME-1);

    return ptr;
}


//object generation
void* smmObj_genNode(char* name, smmNode_e type, int credit, int energy)
{
    smmObject_t* ptr = genObject(name);

    if (ptr != NULL)
    {
        ptr->type = type;
        ptr->credit = credit;
        ptr->energy = energy;
    }

    return ptr;
}

void* smmObj_genFood(char* name, int energy)
{
    smmObject_t* ptr = genObject(name);

    if (ptr != NULL)
        ptr->energy = energy;

    return ptr;
}

void* smmObj_genFestival(char* mission)
{
    return genObject(mission);
}

void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade)
{
    smmObject_t* ptr = genObject(lectureName);

    if (ptr != NULL)
    {
        ptr->credit = credit;
        ptr->grade = grade;
    }

    return ptr;
}



//member retrieving
char* smmObj_getName(void* obj)
{
    return ((smmObject_t*)obj)->name;
}

smmNode_e smmObj_getType(void* obj)
{
    return ((smmObject_t*)obj)->type;
}

int smmObj_getCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

int smmObj_getEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

smmGrade_e smmObj_getGrade(void* obj)
{
    return ((smmObject_t*)obj)->grade;
}



//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}



//element to score
float smmObj_getGradeScore(smmGrade_e grade)
{
    return smmGradeScore[grade];
}

