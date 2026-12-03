#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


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
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradePoint[MAX_GRADE] = {
    4.3, 4.0, 3.7,
    3.3, 3.0, 2.7,
    2.3, 2.0, 1.7
};


//structure type definition (main.c에는 보이지 않음 : encapsulation)
typedef struct smmObject {
    char name[MAX_CHARNAME];
    smmObjType_e objType;   //객체의 유형 (보드칸/카드/성적)
    int type;               //노드 유형
    int credit;
    int energy;
    smmObjGrade_e grade;    //성적
} smmObject_t;



//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmObjGrade_e grade)
{
    smmObject_t* ptr;

    ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
    {
        printf("[ERROR] smmObj_genObject() : failed to allocate memory!\n");
        return NULL;
    }

    strcpy(ptr->name, name);
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    //여기서 free 하면 안 됨 : database에 저장되어 계속 사용됨
    return (void*)ptr;
}



//member retrieving
char* smmObj_getObjectName(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->name;
}

int smmObj_getObjectType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->type;
}

int smmObj_getObjectCredit(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->energy;
}

smmObjGrade_e smmObj_getObjectGrade(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->grade;
}



//element to string
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmObjGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "unknown";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(smmObjGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0;
    return smmGradePoint[grade];
}
