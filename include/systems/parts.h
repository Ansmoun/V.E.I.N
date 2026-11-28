#ifndef PARTS_H
#define PARTS_H

#include <stdbool.h>

#define MAX_PARTS 100
#define MAX_PART_NAME_LENGTH 64
#define MAX_PART_CATEGORY_LENGTH 32

typedef enum {
    PART_CATEGORY_ENGINE,
    PART_CATEGORY_TURBO,
    PART_CATEGORY_TRANSMISSION,
    PART_CATEGORY_SUSPENSION,
    PART_CATEGORY_TIRES,
    PART_CATEGORY_BRAKES,
    PART_CATEGORY_ECU,
    PART_CATEGORY_NITRO,
    PART_CATEGORY_COUNT
} PartCategory;

typedef struct {
    int id;
    char name[MAX_PART_NAME_LENGTH];
    PartCategory category;
    float price;
    float weight;
    
    float accelMultiplier;
    float maxSpeedMultiplier;
    float gripMultiplier;
    float brakingMultiplier;
    float handlingMultiplier;
    float weightMultiplier;
    
    float degradationRate;
    float turboLag;
    float nitroDuration;
    float nitroBoost;
    
    bool owned;
    
    char description[128];
} Part;

void InitPartsSystem(void);
void ClosePartsSystem(void);
const Part* GetPartById(int id);
int GetPartsByCategory(PartCategory category, const Part** outArray, int maxSize);
int GetTotalPartsCount(void);
const char* GetPartCategoryName(PartCategory category);
void PrintAllParts(void);

#endif
