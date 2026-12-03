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
static int player_nr;


//player structure : 배열 대신 포인터로 선언하고 플레이어 수 입력 후 동적 할당
typedef struct player {
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int accumCredit;
    int flag_graduate;
    int flag_experiment;    //실험 중 여부
    int expThreshold;       //실험 성공 기준값
} player_t;

static player_t *cur_player = NULL;


//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmObjGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player); //print all the grade history of the player
void freeAll(void); //release all dynamic memory



//입력 버퍼 비우기 (fflush(stdin)은 Windows에서만 동작하므로 직접 비움)
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

//입력 스트림이 끝나면(EOF, 예: Ctrl+Z) 무한 반복하지 않도록 메모리 반납 후 종료
static void checkInputEnd(void)
{
    if (feof(stdin))
    {
        printf("\n[ERROR] input stream is closed. the game is terminated.\n");
        freeAll();
        exit(0);
    }
}


int isGraduated(void)
{
    int i;
    for (i=0;i<player_nr;i++)
    {
        if (cur_player[i].flag_graduate == 1)
            return 1;
    }
    return 0;
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    cur_player = (player_t*)malloc(n * sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate memory for players!\n");
        exit(-1);
    }

    for (i=0;i<n;i++)
    {
        printf("Input player %i's name: ", i);
        if (scanf("%s", cur_player[i].name) != 1)
            checkInputEnd();
        clearInputBuffer();

        cur_player[i].position = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].accumCredit = 0;
        cur_player[i].flag_graduate = 0;
        cur_player[i].flag_experiment = 0;
        cur_player[i].expThreshold = 0;
    }
}


void printPlayerStatus(void)
{
    int i;
    void* boardPtr;

    printf("\n\n========================== PLAYER STATUS ==========================\n");
    for (i=0;i<player_nr;i++)
    {
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[i].position);
        printf("%s at %i.%s(%s), experiment: %s, credit %i, energy %i\n",
               cur_player[i].name,
               cur_player[i].position,
               smmObj_getObjectName(boardPtr),
               smmObj_getTypeName(smmObj_getObjectType(boardPtr)),
               cur_player[i].flag_experiment ? "yes" : "no",
               cur_player[i].accumCredit,
               cur_player[i].energy);
    }
    printf("===================================================================\n");
}


void printGrades(int player)
{
    int i;
    void* gradePtr;
    int listNo = LISTNO_OFFSET_GRADE + player;

    printf("\n---------- Grade history of %s ----------\n", cur_player[player].name);
    for (i=0;i<smmdb_len(listNo);i++)
    {
        gradePtr = smmdb_getData(listNo, i);
        printf("%-20s : credit %2i, grade %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    if (smmdb_len(listNo) == 0)
        printf("(no lecture taken yet)\n");
    else
        printf("Average grade : %.2f\n", calcAverageGrade(player));
    printf("------------------------------------------\n");
}


float calcAverageGrade(int player)
{
    int i;
    void* gradePtr;
    int listNo = LISTNO_OFFSET_GRADE + player;
    int totalCredit = 0;
    float sum = 0.0;

    for (i=0;i<smmdb_len(listNo);i++)
    {
        gradePtr = smmdb_getData(listNo, i);
        sum += smmObj_getGradePoint(smmObj_getObjectGrade(gradePtr)) * smmObj_getObjectCredit(gradePtr);
        totalCredit += smmObj_getObjectCredit(gradePtr);
    }

    if (totalCredit == 0)
        return 0.0;
    return sum / totalCredit;
}


void* findGrade(int player, char *lectureName)
{
    int i;
    void* gradePtr;
    int listNo = LISTNO_OFFSET_GRADE + player;

    for (i=0;i<smmdb_len(listNo);i++)
    {
        gradePtr = smmdb_getData(listNo, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


smmObjGrade_e takeLecture(int player, char *lectureName, int credit)
{
    void* gradePtr;
    smmObjGrade_e grade = (smmObjGrade_e)(rand() % SMMGRADE_MAX);

    //성적 구조체 생성 후 플레이어의 성적 리스트에 저장
    gradePtr = smmObj_genObject(lectureName, smmObjType_grade, SMMNODE_TYPE_LECTURE, credit, 0, grade);
    if (gradePtr == NULL)
    {
        printf("[ERROR] failed to generate grade object (memory allocation failed)!\n");
        return grade;
    }
    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);

    return grade;
}


int rolldie(int player)
{
    char c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    checkInputEnd();
    if (c != '\n')
        clearInputBuffer();

    if (c == 'g')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


//find the first node of the given type (e.g. laboratory)
static int findNodeOfType(int type)
{
    int i;
    for (i=0;i<board_nr;i++)
    {
        if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == type)
            return i;
    }
    return -1;
}


//action code when a player stays at a node
void actionNode(int player, int die_result)
{
    void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    int type = smmObj_getObjectType(boardPtr);
    char* name = smmObj_getObjectName(boardPtr);
    int credit = smmObj_getObjectCredit(boardPtr);
    int energy = smmObj_getObjectEnergy(boardPtr);
    void* cardPtr;
    int choice;
    int dieResult;
    int labPos;

    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
            if (findGrade(player, name) != NULL)
            {
                printf(" -> %s already took the lecture %s. (no retake)\n", cur_player[player].name, name);
            }
            else if (cur_player[player].energy < energy)
            {
                printf(" -> %s is too tired to take the lecture %s (energy %i < %i).\n",
                       cur_player[player].name, name, cur_player[player].energy, energy);
            }
            else
            {
                do {
                    printf(" -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? (1:join, 0:drop) : ",
                           name, credit, energy);
                    if (scanf("%d", &choice) != 1)
                        choice = -1;
                    checkInputEnd();
                    clearInputBuffer();
                } while (choice != 0 && choice != 1);

                if (choice == 1)
                {
                    smmObjGrade_e grade = takeLecture(player, name, credit);
                    cur_player[player].accumCredit += credit;
                    cur_player[player].energy -= energy;
                    printf(" -> %s successfully takes the lecture %s with grade %s (average : %.2f, remained energy : %i)\n",
                           cur_player[player].name, name, smmObj_getGradeName(grade),
                           calcAverageGrade(player), cur_player[player].energy);
                }
                else
                {
                    printf(" -> %s dropped the lecture %s!\n", cur_player[player].name, name);
                }
            }
            break;

        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += energy;
            printf(" -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, cur_player[player].energy);
            break;

        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].flag_experiment == 1)
            {
                dieResult = die_result;    //이번 턴에 굴린 주사위로 실험
                cur_player[player].energy -= energy;
                printf(" -> Experiment time! %s rolled %i (success threshold : %i), energy -%i (remained : %i)\n",
                       cur_player[player].name, dieResult, cur_player[player].expThreshold,
                       energy, cur_player[player].energy);
                if (dieResult >= cur_player[player].expThreshold)
                {
                    printf(" -> Experiment succeeded! %s can exit this lab!\n", cur_player[player].name);
                    cur_player[player].flag_experiment = 0;
                }
                else
                {
                    printf(" -> Experiment failed! %s needs more experiment...\n", cur_player[player].name);
                }
            }
            else
            {
                printf(" -> This is a laboratory. %s is not in experiment, so just passes by.\n", cur_player[player].name);
            }
            break;

        case SMMNODE_TYPE_HOME:
            //집을 지나칠 때의 보충은 goForward()에서 처리
            printf(" -> %s is at home. (energy : %i)\n", cur_player[player].name, cur_player[player].energy);
            break;

        case SMMNODE_TYPE_GOTOLAB:
            labPos = findNodeOfType(SMMNODE_TYPE_LABORATORY);
            if (labPos >= 0)
            {
                cur_player[player].position = labPos;
                cur_player[player].flag_experiment = 1;
                cur_player[player].expThreshold = rand()%MAX_DIE + 1;
                printf(" -> OMG! This is experiment time!! %s goes to the lab (%s).\n",
                       cur_player[player].name, smmObj_getObjectName(smmdb_getData(LISTNO_NODE, labPos)));
            }
            break;

        case SMMNODE_TYPE_FOODCHANCE:
            printf(" -> %s gets a food chance! press any key to pick a food card: ", cur_player[player].name);
            clearInputBuffer();
            cardPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            cur_player[player].energy += smmObj_getObjectEnergy(cardPtr);
            printf(" -> %s picks %s and charges %i (remained energy : %i)\n",
                   cur_player[player].name, smmObj_getObjectName(cardPtr),
                   smmObj_getObjectEnergy(cardPtr), cur_player[player].energy);
            break;

        case SMMNODE_TYPE_FESTIVAL:
            printf(" -> %s participates to Snow Festival! press any key to pick a festival card: ", cur_player[player].name);
            clearInputBuffer();
            cardPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf(" -> MISSION : %s\n", smmObj_getObjectName(cardPtr));
            printf(" -> (Press any key when mission is ended.)");
            clearInputBuffer();
            break;

        default:
            break;
    }
}


void goForward(int player, int step)
{
    int i;
    void* boardPtr;

    printf(" => %s goes ", cur_player[player].name);
    for (i=0;i<step;i++)
    {
        cur_player[player].position = (cur_player[player].position + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        printf("-> %s ", smmObj_getObjectName(boardPtr));

        //집을 지나거나 도착하면 에너지 보충 및 졸업 여부 확인
        if (smmObj_getObjectType(boardPtr) == SMMNODE_TYPE_HOME)
        {
            if (cur_player[player].accumCredit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                printf("\n => %s has enough credits and comes home. GRADUATED!!\n", cur_player[player].name);
                return;
            }
            cur_player[player].energy += smmObj_getObjectEnergy(boardPtr);
            printf("(home! energy +%i) ", smmObj_getObjectEnergy(boardPtr));
        }
    }
    printf("\n");
}


void freeAll(void)
{
    int i;

    //리스트에 저장된 노드와 객체를 모두 반납 (deleteData 내부에서 obj도 free됨)
    //제공된 smm_database.c를 그대로 쓰기 위해 맨 뒤 노드부터 지우고,
    //지우기 전에 getData(0)으로 탐색 시작점을 유효한 첫 노드로 맞춰줌
    int listCnt = LISTNO_OFFSET_GRADE + ((cur_player != NULL) ? player_nr : 0);

    for (i=0;i<listCnt;i++)
    {
        while (smmdb_len(i) > 0)
        {
            smmdb_getData(i, 0);
            smmdb_deleteData(i, smmdb_len(i)-1);
        }
    }

    free(cur_player);
    cur_player = NULL;
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;
    void* objPtr;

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
    while (fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        objPtr = smmObj_genObject(name, smmObjType_board, type, credit, energy, 0);
        if (objPtr == NULL || smmdb_addTail(LISTNO_NODE, objPtr) != 0)
        {
            printf("[ERROR] failed to store board node %s\n", name);
            fclose(fp);
            return -1;
        }
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    for (i=0;i<board_nr;i++)
    {
        objPtr = smmdb_getData(LISTNO_NODE, i);
        printf("node %2i : %-16s, %-12s, credit %2i, energy %2i\n", i,
               smmObj_getObjectName(objPtr),
               smmObj_getTypeName(smmObj_getObjectType(objPtr)),
               smmObj_getObjectCredit(objPtr),
               smmObj_getObjectEnergy(objPtr));
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        objPtr = smmObj_genObject(name, smmObjType_card, SMMNODE_TYPE_FOODCHANCE, 0, energy, 0);
        if (objPtr == NULL || smmdb_addTail(LISTNO_FOODCARD, objPtr) != 0)
        {
            fclose(fp);
            return -1;
        }
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%s", name) == 1) //read a festival card string
    {
        //store the parameter set
        objPtr = smmObj_genObject(name, smmObjType_card, SMMNODE_TYPE_FESTIVAL, 0, 0, 0);
        if (objPtr == NULL || smmdb_addTail(LISTNO_FESTCARD, objPtr) != 0)
        {
            fclose(fp);
            return -1;
        }
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    if (board_nr == 0 || food_nr == 0 || festival_nr == 0)
    {
        printf("[ERROR] configuration is empty!\n");
        return -1;
    }



    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\n\ninput player no. (1 ~ %i) : ", MAX_PLAYER);
        if (scanf("%d", &player_nr) != 1)
            player_nr = 0;
        checkInputEnd();
        clearInputBuffer();
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    //초기 에너지 = 집(0번 칸)의 에너지
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        //4-2. die rolling (if not in experiment)
        printf("\n[%s's turn]", cur_player[turn].name);
        die_result = rolldie(turn);

        if (cur_player[turn].flag_experiment == 1)
        {
            //실험 중에는 이동하지 않고 실험실에서 주사위로 실험
            printf(" => die result : %i (%s is in experiment, stays in the lab)\n", die_result, cur_player[turn].name);
        }
        else
        {
            //4-3. go forward
            printf(" => die result : %i\n", die_result);
            goForward(turn, die_result);
        }

        //4-4. take action at the destination node of the board
        if (cur_player[turn].flag_graduate == 0)
            actionNode(turn, die_result);

        //4-5. next turn
        if (cur_player[turn].flag_graduate == 0)
            turn = (turn + 1) % player_nr;
    }

    //게임 종료 : 승자 플레이어의 성적 출력
    printf("\n\n******************** GAME OVER ********************\n");
    printf("Winner : %s (credit %i)\n", cur_player[turn].name, cur_player[turn].accumCredit);
    printGrades(turn);

    freeAll();

    return 0;
}
