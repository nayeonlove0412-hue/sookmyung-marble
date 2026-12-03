//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
typedef enum {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_EXPERIMENT,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL,
    SMMNODE_TYPE_MAX
} smmNode_e;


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
typedef enum {
    SMMGRADE_AP = 0,
    SMMGRADE_A0,
    SMMGRADE_AM,
    SMMGRADE_BP,
    SMMGRADE_B0,
    SMMGRADE_BM,
    SMMGRADE_CP,
    SMMGRADE_C0,
    SMMGRADE_CM,
    SMMGRADE_MAX
} smmGrade_e;


//object generation
void* smmObj_genNode(char* name, smmNode_e type, int credit, int energy);
void* smmObj_genFood(char* name, int energy);
void* smmObj_genFestival(char* mission);
void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade);

//member retrieving
char* smmObj_getName(void* obj);        //node, food card, festival card (mission), grade (lecture name)
smmNode_e smmObj_getType(void* obj);    //node
int smmObj_getCredit(void* obj);        //node, grade
int smmObj_getEnergy(void* obj);        //node, food card
smmGrade_e smmObj_getGrade(void* obj);  //grade

//element to string
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);

//element to score
float smmObj_getGradeScore(smmGrade_e grade);


#endif /* smm_object_h */
