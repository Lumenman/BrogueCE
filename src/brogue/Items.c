/*
 *  Items.c
 *  Brogue
 *
 *  Created by Brian Walker on 1/17/09.
 *  Copyright 2012. All rights reserved.
 *
 *  This file is part of Brogue.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Affero General Public License as
 *  published by the Free Software Foundation, either version 3 of the
 *  License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Affero General Public License for more details.
 *
 *  You should have received a copy of the GNU Affero General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <math.h>

#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"

#define MAGIC_POLARITY_BENEVOLENT 1
#define MAGIC_POLARITY_MALEVOLENT -1
#define MAGIC_POLARITY_NEUTRAL 0
#define MAGIC_POLARITY_ANY 0

item *initializeItem(void) {
    short i;
    item *theItem;

    theItem = (item *) malloc(sizeof(item));
    memset(theItem, '\0', sizeof(item) );

    theItem->category = 0;
    theItem->kind = 0;
    theItem->flags = 0;
    theItem->displayChar = '&';
    theItem->foreColor = &itemColor;
    theItem->inventoryColor = &white;
    theItem->inventoryLetter = '\0';
    theItem->armor = 0;
    theItem->strengthRequired = 0;
    theItem->enchant1 = 0;
    theItem->enchant2 = 0;
    theItem->timesEnchanted = 0;
    theItem->vorpalEnemy = 0;
    theItem->charges = 0;
    theItem->quantity = 1;
    theItem->quiverNumber = 0;
    theItem->originDepth = 0;
    theItem->inscription[0] = '\0';
    theItem->lastUsed[0] = 0;
    theItem->lastUsed[1] = 0;
    theItem->lastUsed[2] = 0;
    theItem->nextItem = NULL;

    for (i=0; i < KEY_ID_MAXIMUM; i++) {
        theItem->keyLoc[i].loc = (pos){ 0, 0 };
        theItem->keyLoc[i].machine = 0;
        theItem->keyLoc[i].disposableHere = false;
    }
    return theItem;
}

// Allocates space, generates a specified item (or random category/kind if -1)
// and returns a pointer to that item. The item is not given a location here
// and is not inserted into the item chain!
item *generateItem(unsigned short theCategory, short theKind) {
    item *theItem = initializeItem();
    makeItemInto(theItem, theCategory, theKind);
    return theItem;
}

static unsigned long pickItemCategory(unsigned long theCategory) {
    short i, sum, randIndex;
    unsigned short correspondingCategories[13] =    {GOLD,  SCROLL, POTION, STAFF,  WAND,   WEAPON, ARMOR,  FOOD,   RING,   CHARM,    AMULET,   GEM,    KEY};

    sum = 0;

    for (i=0; i<13; i++) {
        if (theCategory <= 0 || theCategory & correspondingCategories[i]) {
            sum += itemGenerationProbabilities[i];
        }
    }

    if (sum == 0) {
        return theCategory; // e.g. when you pass in AMULET or GEM, since they have no frequency
    }

    randIndex = rand_range(1, sum);

    for (i=0; ; i++) {
        if (theCategory <= 0 || theCategory & correspondingCategories[i]) {
            if (randIndex <= itemGenerationProbabilities[i]) {
                return correspondingCategories[i];
            }
            randIndex -= itemGenerationProbabilities[i];
        }
    }
}

/// @brief Pick a random item category for hallucination
/// @return the category
enum itemCategory getHallucinatedItemCategory(void) {
    const enum itemCategory itemCategories[10] = {FOOD, WEAPON, ARMOR, POTION, SCROLL, STAFF, WAND, RING, CHARM, GOLD};
    return itemCategories[rand_range(0, 9)];
}

/// @brief Gets the glyph used to represent an item of the given category
/// @param theCategory The item category
/// @return The glyph
enum displayGlyph getItemCategoryGlyph(const enum itemCategory theCategory) {

    switch (theCategory) {
        case FOOD:
            return G_FOOD;
        case WEAPON:
            return G_WEAPON;
        case ARMOR:
            return G_ARMOR;
        case SCROLL:
            return G_SCROLL;
        case POTION:
            return G_POTION;
        case STAFF:
            return G_STAFF;
        case WAND:
            return G_WAND;
        case GEM:
            return G_GEM;
        case RING:
            return G_RING;
        case CHARM:
            return G_CHARM;
        case KEY:
            return G_KEY;
        case GOLD:
            return G_GOLD;
        case AMULET:
            return G_AMULET;
        default:
            break;
    }
    return 0;
}

/// @brief Checks if an item is a throwing weapon
/// @param theItem the item
/// @return true if the item is a throwing weapon
static boolean itemIsThrowingWeapon(const item *theItem) {
    if (theItem && (theItem->category == WEAPON)
        && ((theItem->kind == DART) || (theItem->kind == JAVELIN) || (theItem->kind == INCENDIARY_DART))) {

        return true;
    }
    return false;
}

boolean itemIsHeavyWeapon(const item *theItem) {
    if (theItem && theItem->category == WEAPON && !itemIsThrowingWeapon(theItem)
        && weaponTable[theItem->kind].strengthRequired > 15) {
        return true;
    }
    return false;
}

boolean itemIsPositivelyEnchanted(const item *theItem) {
    return theItem->enchant1 > 0;
}

// Sets an item to the given type and category (or chooses randomly if -1) with all other stats
item *makeItemInto(item *theItem, unsigned long itemCategory, short itemKind) {
    const itemTable *theEntry = NULL;

    if (itemCategory <= 0) {
        itemCategory = ALL_ITEMS;
    }

    itemCategory = pickItemCategory(itemCategory);

    theItem->category = itemCategory;
    theItem->displayChar = getItemCategoryGlyph(theItem->category);

    switch (itemCategory) {

        case FOOD:
            if (itemKind < 0) {
                itemKind = chooseKind(foodTable, NUMBER_FOOD_KINDS);
            }
            theEntry = &foodTable[itemKind];
            theItem->flags |= ITEM_IDENTIFIED;
            break;

        case WEAPON:
            if (itemKind < 0) {
                itemKind = chooseKind(weaponTable, NUMBER_WEAPON_KINDS);
            }
            theEntry = &weaponTable[itemKind];
            theItem->damage = weaponTable[itemKind].range;
            theItem->strengthRequired = weaponTable[itemKind].strengthRequired;

            switch (itemKind) {
                case DAGGER:
                    theItem->flags |= ITEM_SNEAK_ATTACK_BONUS;
                    break;
                case MACE:
                case HAMMER:
                    theItem->flags |= ITEM_ATTACKS_STAGGER;
                    break;
                case WHIP:
                    theItem->flags |= ITEM_ATTACKS_EXTEND;
                    break;
                case RAPIER:
                    theItem->flags |= (ITEM_ATTACKS_QUICKLY | ITEM_LUNGE_ATTACKS);
                    break;
                case FLAIL:
                    theItem->flags |= ITEM_PASS_ATTACKS;
                    break;
                case SPEAR:
                case PIKE:
                    theItem->flags |= ITEM_ATTACKS_PENETRATE;
                    break;
                case AXE:
                case WAR_AXE:
                    theItem->flags |= ITEM_ATTACKS_ALL_ADJACENT;
                    break;
                default:
                    break;
            }

            if (rand_percent(40)) {
                theItem->enchant1 += rand_range(1, 3);
                if (rand_percent(50)) {
                    // cursed
                    theItem->enchant1 *= -1;
                    theItem->flags |= ITEM_CURSED;
                    if (rand_percent(33)) { // give it a bad runic
                        theItem->enchant2 = rand_range(NUMBER_GOOD_WEAPON_ENCHANT_KINDS, NUMBER_WEAPON_RUNIC_KINDS - 1);
                        theItem->flags |= ITEM_RUNIC;
                    }
                } else if (rand_range(3, 10)
                           * ((theItem->flags & ITEM_ATTACKS_STAGGER) ? 2 : 1)
                           / ((theItem->flags & ITEM_ATTACKS_QUICKLY) ? 2 : 1)
                           / ((theItem->flags & ITEM_ATTACKS_EXTEND) ? 2 : 1)
                           > theItem->damage.lowerBound) {
                    // give it a good runic; lower damage items are more likely to be runic
                    theItem->enchant2 = rand_range(0, NUMBER_GOOD_WEAPON_ENCHANT_KINDS - 1);
                    theItem->flags |= ITEM_RUNIC;
                    if (theItem->enchant2 == W_SLAYING) {
                        theItem->vorpalEnemy = chooseVorpalEnemy();
                    }
                } else {
                    while (rand_percent(10)) {
                        theItem->enchant1++;
                    }
                }
            }
            if (itemKind == DART || itemKind == INCENDIARY_DART || itemKind == JAVELIN) {
                if (itemKind == INCENDIARY_DART) {
                    theItem->quantity = rand_range(3, 6);
                } else {
                    theItem->quantity = rand_range(5, 18);
                }
                theItem->quiverNumber = rand_range(1, 60000);
                theItem->flags &= ~(ITEM_CURSED | ITEM_RUNIC); // throwing weapons can't be cursed or runic
                theItem->enchant1 = 0; // throwing weapons can't be magical
            }
            theItem->charges = gameConst->weaponKillsToAutoID; // kill 20 enemies to auto-identify
            break;

        case ARMOR:
            if (itemKind < 0) {
                itemKind = chooseKind(armorTable, NUMBER_ARMOR_KINDS);
            }
            theEntry = &armorTable[itemKind];
            theItem->armor = randClump(armorTable[itemKind].range);
            theItem->strengthRequired = armorTable[itemKind].strengthRequired;
            theItem->charges = gameConst->armorDelayToAutoID; // this many turns until it reveals its enchants and whether runic
            if (rand_percent(40)) {
                theItem->enchant1 += rand_range(1, 3);
                if (rand_percent(50)) {
                    // cursed
                    theItem->enchant1 *= -1;
                    theItem->flags |= ITEM_CURSED;
                    if (rand_percent(33)) { // give it a bad runic
                        theItem->enchant2 = rand_range(NUMBER_GOOD_ARMOR_ENCHANT_KINDS, NUMBER_ARMOR_ENCHANT_KINDS - 1);
                        theItem->flags |= ITEM_RUNIC;
                    }
                } else if (rand_range(0, 95) > theItem->armor) { // give it a good runic
                    theItem->enchant2 = rand_range(0, NUMBER_GOOD_ARMOR_ENCHANT_KINDS - 1);
                    theItem->flags |= ITEM_RUNIC;
                    if (theItem->enchant2 == A_IMMUNITY) {
                        theItem->vorpalEnemy = chooseVorpalEnemy();
                    }
                } else {
                    while (rand_percent(10)) {
                        theItem->enchant1++;
                    }
                }
            }
            break;
        case SCROLL:
            if (itemKind < 0) {
                itemKind = chooseKind(scrollTable, gameConst->numberScrollKinds);
            }
            theEntry = &scrollTable[itemKind];
            theItem->flags |= ITEM_FLAMMABLE;
            break;
        case POTION:
            if (itemKind < 0) {
                itemKind = chooseKind(potionTable, gameConst->numberPotionKinds);
            }
            theEntry = &potionTable[itemKind];
            break;
        case STAFF:
            if (itemKind < 0) {
                itemKind = chooseKind(staffTable, NUMBER_STAFF_KINDS);
            }
            theEntry = &staffTable[itemKind];
            theItem->charges = 2;
            if (rand_percent(50)) {
                theItem->charges++;
                if (rand_percent(15)) {
                    theItem->charges++;
                    while (rand_percent(10)) {
                        theItem->charges++;
                    }
                }
            }
            theItem->enchant1 = theItem->charges;
            theItem->enchant2 = (itemKind == STAFF_BLINKING || itemKind == STAFF_OBSTRUCTION ? 1000 : 500); // start with no recharging mojo
            break;
        case WAND:
            if (itemKind < 0) {
                itemKind = chooseKind(wandTable, gameConst->numberWandKinds);
            }
            theEntry = &(wandTable[itemKind]);
            theItem->charges = randClump(wandTable[itemKind].range);
            break;
        case RING:
            if (itemKind < 0) {
                itemKind = chooseKind(ringTable, NUMBER_RING_KINDS);
            }
            theEntry = &ringTable[itemKind];
            theItem->enchant1 = randClump(ringTable[itemKind].range);
            theItem->charges = gameConst->ringDelayToAutoID; // how many turns of being worn until it auto-identifies
            if (rand_percent(16)) {
                // cursed
                theItem->enchant1 *= -1;
                theItem->flags |= ITEM_CURSED;
            } else {
                while (rand_percent(10)) {
                    theItem->enchant1++;
                }
            }
            break;
        case CHARM:
            if (itemKind < 0) {
                itemKind = chooseKind(charmTable, gameConst->numberCharmKinds);
            }
            theItem->charges = 0; // Charms are initially ready for use.
            theItem->enchant1 = randClump(charmTable[itemKind].range);
            while (rand_percent(7)) {
                theItem->enchant1++;
            }
            theItem->flags |= ITEM_IDENTIFIED;
            break;
        case GOLD:
            theEntry = NULL;
            theItem->quantity = rand_range(50 + rogue.depthLevel * 10 * gameConst->depthAccelerator, 100 + rogue.depthLevel * 15 * gameConst->depthAccelerator);
            break;
        case AMULET:
            theEntry = NULL;
            itemKind = 0;
            theItem->flags |= ITEM_IDENTIFIED;
            break;
        case GEM:
            theEntry = NULL;
            itemKind = 0;
            theItem->flags |= ITEM_IDENTIFIED;
            break;
        case KEY:
            theEntry = NULL;
            theItem->flags |= ITEM_IDENTIFIED;
            break;
        default:
            theEntry = NULL;
            message("что-то пошло совсем не так!", REQUIRE_ACKNOWLEDGMENT);
            break;
    }
    if (theItem
        && !(theItem->flags & ITEM_IDENTIFIED)
        && (!(theItem->category & (POTION | SCROLL) ) || (theEntry && !theEntry->identified))) {

        theItem->flags |= ITEM_CAN_BE_IDENTIFIED;
    }
    theItem->kind = itemKind;

    return theItem;
}

short chooseKind(const itemTable *theTable, short numKinds) {
    short i, totalFrequencies = 0, randomFrequency;
    for (i=0; i<numKinds; i++) {
        totalFrequencies += max(0, theTable[i].frequency);
    }
    randomFrequency = rand_range(1, totalFrequencies);
    for (i=0; randomFrequency > theTable[i].frequency; i++) {
        randomFrequency -= max(0, theTable[i].frequency);
    }
    return i;
}

// Places an item at (x,y) if provided or else a random location if they're 0. Inserts item into the floor list.
item *placeItemAt(item *theItem, pos dest) {
    enum dungeonLayers layer;
    char theItemName[DCOLS], buf[COLS * 2];

    // If no valid position is supplied by the caller, choose a random one instead.
    if (!isPosInMap(dest)) {
        randomMatchingLocation(&dest, FLOOR, NOTHING, -1);
    }

    theItem->loc = dest;

    removeItemFromChain(theItem, floorItems); // just in case; double-placing an item will result in game-crashing loops in the item list
    addItemToChain(theItem, floorItems);
    pmapAt(theItem->loc)->flags |= HAS_ITEM;
    if ((theItem->flags & ITEM_MAGIC_DETECTED) && itemMagicPolarity(theItem)) {
        pmapAt(theItem->loc)->flags |= ITEM_DETECTED;
    }
    if (cellHasTerrainFlag(dest, T_IS_DF_TRAP)
        && !cellHasTerrainFlag(dest, T_MOVES_ITEMS)
        && !(pmapAt(dest)->flags & PRESSURE_PLATE_DEPRESSED)) {

        pmapAt(dest)->flags |= PRESSURE_PLATE_DEPRESSED;
        if (playerCanSee(dest.x, dest.y)) {
            if (cellHasTMFlag(dest, TM_IS_SECRET)) {
                discover(dest.x, dest.y);
                refreshDungeonCell(dest);
            }
            itemNameCase(theItem, theItemName, false, false, NULL, RU_INS);
            sprintf(buf, "под %s щёлкает нажимная плита!", theItemName);
            message(buf, REQUIRE_ACKNOWLEDGMENT);
        }
        for (layer = 0; layer < NUMBER_TERRAIN_LAYERS; layer++) {
            if (tileCatalog[pmapAt(dest)->layers[layer]].flags & T_IS_DF_TRAP) {
                spawnDungeonFeature(dest.x, dest.y, &(dungeonFeatureCatalog[tileCatalog[pmapAt(dest)->layers[layer]].fireType]), true, false);
                promoteTile(dest.x, dest.y, layer, false);
            }
        }
    }
    return theItem;
}

static void fillItemSpawnHeatMap(unsigned short heatMap[DCOLS][DROWS], unsigned short heatLevel, pos loc) {
    if (pmapAt(loc)->layers[DUNGEON] == DOOR) {
        heatLevel += 10;
    } else if (pmapAt(loc)->layers[DUNGEON] == SECRET_DOOR) {
        heatLevel += 3000;
    }
    if (heatMap[loc.x][loc.y] > heatLevel) {
        heatMap[loc.x][loc.y] = heatLevel;
    }
    for (enum directions dir = 0; dir < 4; dir++) {
        pos neighbor = posNeighborInDirection(loc, dir);
        if (isPosInMap(neighbor)
            && !cellHasTerrainFlag(neighbor, T_IS_DEEP_WATER | T_LAVA_INSTA_DEATH | T_AUTO_DESCENT)
            && isPassableOrSecretDoor(neighbor)
            && heatLevel < heatMap[neighbor.x][neighbor.y]) {

            fillItemSpawnHeatMap(heatMap, heatLevel, neighbor);
        }
    }
}

static void coolHeatMapAt(unsigned short heatMap[DCOLS][DROWS], pos loc, unsigned long *totalHeat) {
    short k, l;
    unsigned short currentHeat;

    currentHeat = heatMap[loc.x][loc.y];
    if (currentHeat == 0) {
        return;
    }
    *totalHeat -= heatMap[loc.x][loc.y];
    heatMap[loc.x][loc.y] = 0;

    // lower the heat near the chosen location
    for (k = -5; k <= 5; k++) {
        for (l = -5; l <= 5; l++) {
            if (coordinatesAreInMap(loc.x+k, loc.y+l) && heatMap[loc.x+k][loc.y+l] == currentHeat) {
                heatMap[loc.x+k][loc.y+l] = max(1, heatMap[loc.x+k][loc.y+l]/10);
                *totalHeat -= (currentHeat - heatMap[loc.x+k][loc.y+l]);
            }
        }
    }
}

// Returns false if no place could be found.
// That should happen only if the total heat is zero.
static boolean getItemSpawnLoc(unsigned short heatMap[DCOLS][DROWS], short *x, short *y, unsigned long *totalHeat) {
    unsigned long randIndex;
    unsigned short currentHeat;
    short i, j;

    if (*totalHeat <= 0) {
        return false;
    }

    randIndex = rand_range(1, *totalHeat);

    //printf("\nrandIndex: %i", randIndex);

    for (i=0; i<DCOLS; i++) {
        for (j=0; j<DROWS; j++) {
            currentHeat = heatMap[i][j];
            if (randIndex <= currentHeat) { // this is the spot!
                *x = i;
                *y = j;
                return true;
            }
            randIndex -= currentHeat;
        }
    }
    brogueAssert(0); // should never get here!
    return false;
}

// Generates and places items for the level. Must pass the location of the up-stairway on the level.
void populateItems(pos upstairs) {
    if (!ITEMS_ENABLED) {
        return;
    }
    unsigned short itemSpawnHeatMap[DCOLS][DROWS];
    short numberOfItems, numberOfGoldPiles, goldBonusProbability;
    unsigned long totalHeat;

    const int POW_GOLD[] = {
        // b^3.05, with b from 0 to 25:
        0, 1, 8, 28, 68, 135, 236, 378, 568, 813, 1122, 1500, 1956, 2497, 3131,
        3864, 4705, 5660, 6738, 7946, 9292, 10783, 12427, 14232, 16204, 18353};
#define aggregateGoldLowerBound(d)  (POW_GOLD[d] + 320 * (d))
#define aggregateGoldUpperBound(d)  (POW_GOLD[d] + 420 * (d))
    const fixpt POW_FOOD[] = {
        // b^1.35 fixed point, with b from 1 to 50 (for future-proofing):
        65536, 167059, 288797, 425854, 575558, 736180, 906488, 1085553, 1272645,
        1467168, 1668630, 1876612, 2090756, 2310749, 2536314, 2767208, 3003211,
        3244126, 3489773, 3739989, 3994624, 4253540, 4516609, 4783712, 5054741,
        5329591, 5608167, 5890379, 6176141, 6465373, 6758000, 7053950, 7353155,
        7655551, 7961076, 8269672, 8581283, 8895856, 9213341, 9533687, 9856849,
        10182782, 10511443, 10842789, 11176783, 11513384, 11852556, 12194264,
        12538472, 12885148};

#ifdef AUDIT_RNG
    char RNGmessage[100];
#endif

    // Store copy of potion and scroll tables, since they are modified during level item generation.
    itemTable *potionTableCopy = calloc(gameConst->numberPotionKinds, sizeof(itemTable));
    itemTable *scrollTableCopy = calloc(gameConst->numberScrollKinds, sizeof(itemTable));

    memcpy(potionTableCopy, potionTable, gameConst->numberPotionKinds * sizeof(itemTable));
    memcpy(scrollTableCopy, scrollTable, gameConst->numberScrollKinds * sizeof(itemTable));

    if (rogue.depthLevel > gameConst->amuletLevel) {
        numberOfItems = lumenstoneDistribution[rogue.depthLevel - gameConst->amuletLevel - 1];
        numberOfGoldPiles = 0;
    } else {
        // Add frequency to metered items memory
        for (int i = 0; i < gameConst->numberMeteredItems; i++) {
            rogue.meteredItems[i].frequency += meteredItemsGenerationTable[i].incrementFrequency;
        }
        numberOfItems = 3;
        while (rand_percent(60)) {
            numberOfItems++;
        }
        if (rogue.depthLevel <= 2) {
            numberOfItems += 2; // 4 extra items to kickstart your career as a rogue
        } else if (rogue.depthLevel <= 4) {
            numberOfItems++; // and 2 more here
        }

        numberOfItems += gameConst->extraItemsPerLevel;

        numberOfGoldPiles = min(5, rogue.depthLevel * gameConst->depthAccelerator / 4);
        for (goldBonusProbability = 60;
             rand_percent(goldBonusProbability) && numberOfGoldPiles <= 10;
             goldBonusProbability -= 15) {

            numberOfGoldPiles++;
        }
        // Adjust the amount of gold if we're past depth 5 and we were below or above
        // the production schedule as of the previous depth.
        if (rogue.depthLevel >= gameConst->goldAdjustmentStartDepth) {
            if (rogue.goldGenerated < aggregateGoldLowerBound(rogue.depthLevel * gameConst->depthAccelerator - 1)) {
                numberOfGoldPiles += 2;
            } else if (rogue.goldGenerated > aggregateGoldUpperBound(rogue.depthLevel * gameConst->depthAccelerator - 1)) {
                numberOfGoldPiles -= 2;
            }
        }
    }

    // Create an item spawn heat map to bias item generation behind secret doors (and, to a lesser
    // extent, regular doors). This is in terms of the number of secret/regular doors that must be
    // passed to reach the area when pathing to it from the upward staircase.
    // This is why there are often several items in well hidden secret rooms. Otherwise,
    // those rooms are usually empty, which is demoralizing after you take the trouble to find them.
    for (int i=0; i<DCOLS; i++) {
        for (int j=0; j<DROWS; j++) {
            itemSpawnHeatMap[i][j] = 50000;
        }
    }
    fillItemSpawnHeatMap(itemSpawnHeatMap, 5, upstairs);
    totalHeat = 0;

#ifdef AUDIT_RNG
    sprintf(RNGmessage, "\n\nInitial heat map for level %i:\n", rogue.currentTurnNumber);
    RNGLog(RNGmessage);
#endif

    for (int j=0; j<DROWS; j++) {
        for (int i=0; i<DCOLS; i++) {
            if (cellHasTerrainFlag((pos){ i, j }, T_OBSTRUCTS_ITEMS | T_PATHING_BLOCKER)
                || (pmap[i][j].flags & (IS_CHOKEPOINT | IN_LOOP | IS_IN_MACHINE))
                || passableArcCount(i, j) > 1) { // Not in walls, hallways, quest rooms, loops or chokepoints, please.

                itemSpawnHeatMap[i][j] = 0;
            } else if (itemSpawnHeatMap[i][j] == 50000) {
                itemSpawnHeatMap[i][j] = 0;
                pmap[i][j].layers[DUNGEON] = WALL; // due to a bug that created occasional isolated one-cell islands;
                                                   // not sure if it's still around, but this is a good-enough failsafe
            }
#ifdef AUDIT_RNG
            sprintf(RNGmessage, "%u%s%s\t%s",
                    itemSpawnHeatMap[i][j],
                    ((pmap[i][j].flags & IS_CHOKEPOINT) ? " (C)": ""), // chokepoint
                    ((pmap[i][j].flags & IN_LOOP) ? " (L)": ""), // loop
                    (i == DCOLS-1 ? "\n" : ""));
            RNGLog(RNGmessage);
#endif
            totalHeat += itemSpawnHeatMap[i][j];
        }
    }

    if (D_INSPECT_LEVELGEN) {
        short **map = allocGrid();
        for (int i=0; i<DCOLS; i++) {
            for (int j=0; j<DROWS; j++) {
                map[i][j] = itemSpawnHeatMap[i][j] * -1;
            }
        }
        dumpLevelToScreen();
        displayGrid(map);
        freeGrid(map);
        temporaryMessage("Item spawn heat map:", REQUIRE_ACKNOWLEDGMENT);
    }

    int randomDepthOffset = 0;
    if (rogue.depthLevel > 2) {
        // Include a random factor in food and potion of life generation to make things slightly less predictable.
        randomDepthOffset = rand_range(-1, 1);
        randomDepthOffset += rand_range(-1, 1);
    }

    for (int i=0; i<numberOfItems; i++) {
        short theCategory = ALL_ITEMS & ~GOLD; // gold is placed separately, below, so it's not a punishment
        short theKind = -1;

        // Set metered item itemTable frequency to memory.
        for (int j = 0; j < gameConst->numberMeteredItems; j++) {
            if (meteredItemsGenerationTable[j].incrementFrequency != 0) {
                if (j >= gameConst->numberScrollKinds) {
                    potionTable[j - gameConst->numberScrollKinds].frequency = rogue.meteredItems[j].frequency;
                } else {
                    scrollTable[j].frequency = rogue.meteredItems[j].frequency;
                }
            }
        }

        // Adjust the desired item category if necessary.
        if ((rogue.foodSpawned + foodTable[RATION].power / 3) * 4 * FP_FACTOR
            <= (POW_FOOD[rogue.depthLevel-1] + (randomDepthOffset * FP_FACTOR)) * foodTable[RATION].power * 45/100) {
            // Guarantee a certain nutrition minimum of the approximate equivalent of one ration every four levels,
            // with more food on deeper levels since they generally take more turns to complete.
            theCategory = FOOD;
            if (rogue.depthLevel > gameConst->amuletLevel) {
                numberOfItems++; // Food isn't at the expense of lumenstones.
            }
        } else if (rogue.depthLevel > gameConst->amuletLevel) {
            theCategory = GEM;
        } else {

            for (int j = 0; j < gameConst->numberMeteredItems; j++) {
                // Create any metered items that reach generation thresholds
                if (meteredItemsGenerationTable[j].levelScaling != 0 &&
                    rogue.meteredItems[j].numberSpawned * meteredItemsGenerationTable[j].genMultiplier + meteredItemsGenerationTable[j].genIncrement <
                    rogue.depthLevel * meteredItemsGenerationTable[j].levelScaling + randomDepthOffset) {
                        theCategory = meteredItemsGenerationTable[j].category;
                        theKind = meteredItemsGenerationTable[j].kind;
                        break;
                }
                // Create any metered items that reach hard by-level guarantees
                if (rogue.depthLevel == meteredItemsGenerationTable[j].levelGuarantee &&
                    rogue.meteredItems[j].numberSpawned < meteredItemsGenerationTable[j].itemNumberGuarantee) {
                        theCategory = meteredItemsGenerationTable[j].category;
                        theKind = meteredItemsGenerationTable[j].kind;
                        break;
                    }
            }
        }

        // Generate the item.
        item *theItem = generateItem(theCategory, theKind);
        theItem->originDepth = rogue.depthLevel;

        if (theItem->category & FOOD) {
            rogue.foodSpawned += foodTable[theItem->kind].power;
            if (D_MESSAGE_ITEM_GENERATION) printf("\n(:)  Depth %i: generated food", rogue.depthLevel);
        }

        // Choose a placement location.
        pos itemPlacementLoc = INVALID_POS;
        if ((theItem->category & FOOD) || ((theItem->category & POTION) && theItem->kind == POTION_STRENGTH)) {
            do {
                randomMatchingLocation(&itemPlacementLoc, FLOOR, NOTHING, -1); // Food and gain strength don't follow the heat map.
            } while (passableArcCount(itemPlacementLoc.x, itemPlacementLoc.y) > 1); // Not in a hallway.
        } else {
            getItemSpawnLoc(itemSpawnHeatMap, &itemPlacementLoc.x, &itemPlacementLoc.y, &totalHeat);
        }
        brogueAssert(isPosInMap(itemPlacementLoc));
        // Cool off the item spawning heat map at the chosen location:
        coolHeatMapAt(itemSpawnHeatMap, itemPlacementLoc, &totalHeat);

        // Remove frequency from spawned metered items memory.
        for (int j = 0; j < gameConst->numberMeteredItems; j++) {
            if ((theItem->category & meteredItemsGenerationTable[j].category) && theItem->kind == meteredItemsGenerationTable[j].kind) {
                if (j >= gameConst->numberScrollKinds) {
                    if (D_MESSAGE_ITEM_GENERATION) printf("\n(!)  Depth %i: generated an %s potion at %i frequency", rogue.depthLevel, potionTable[j - gameConst->numberScrollKinds].name, rogue.meteredItems[j].frequency);
                } else {
                    if (D_MESSAGE_ITEM_GENERATION) printf("\n(?)  Depth %i: generated an %s scroll at %i frequency", rogue.depthLevel, scrollTable[j].name, rogue.meteredItems[j].frequency);
                }
                rogue.meteredItems[j].frequency -= meteredItemsGenerationTable[j].decrementFrequency;
                rogue.meteredItems[j].numberSpawned++;
            }
        }

        // Place the item.
        placeItemAt(theItem, itemPlacementLoc); // Random valid location already obtained according to heat map.
        brogueAssert(!cellHasTerrainFlag(itemPlacementLoc, T_OBSTRUCTS_PASSABILITY));

        if (D_INSPECT_LEVELGEN) {
            short **map = allocGrid();
            short i2, j2;
            for (i2=0; i2<DCOLS; i2++) {
                for (j2=0; j2<DROWS; j2++) {
                    map[i2][j2] = itemSpawnHeatMap[i2][j2] * -1;
                }
            }
            dumpLevelToScreen();
            displayGrid(map);
            freeGrid(map);
            plotCharWithColor(theItem->displayChar, mapToWindow(itemPlacementLoc), &black, &purple);
            temporaryMessage("Added an item.", REQUIRE_ACKNOWLEDGMENT);
        }
    }

    // Now generate gold.
    for (int i=0; i<numberOfGoldPiles; i++) {
        item *theItem = generateItem(GOLD, -1);
        pos itemPlacementLoc = INVALID_POS;
        getItemSpawnLoc(itemSpawnHeatMap, &itemPlacementLoc.x, &itemPlacementLoc.y, &totalHeat);
        coolHeatMapAt(itemSpawnHeatMap, itemPlacementLoc, &totalHeat);
        placeItemAt(theItem, itemPlacementLoc);
        rogue.goldGenerated += theItem->quantity;
    }

    if (D_INSPECT_LEVELGEN) {
        dumpLevelToScreen();
        temporaryMessage("Added gold.", REQUIRE_ACKNOWLEDGMENT);
    }

    // No enchant scrolls or strength/life potions can spawn except via initial
    // item population or blueprints that create them specifically.

    // Restore potion and scroll tables which sets the frequency of these items
    // to zero.

    memcpy(potionTable, potionTableCopy, gameConst->numberPotionKinds * sizeof(itemTable));
    memcpy(scrollTable, scrollTableCopy, gameConst->numberScrollKinds * sizeof(itemTable));

    free(potionTableCopy);
    free(scrollTableCopy);

    if (D_MESSAGE_ITEM_GENERATION) printf("\n---- Depth %i: %lu gold generated so far.", rogue.depthLevel, rogue.goldGenerated);
}

// Name of this function is a bit misleading -- basically returns true iff the item will stack without consuming an extra slot
// i.e. if it's a throwing weapon with a sibling already in your pack. False for potions and scrolls.
static boolean itemWillStackWithPack(item *theItem) {
    item *tempItem;
    if (theItem->category & GEM) {
        for (tempItem = packItems->nextItem;
             tempItem != NULL && !((tempItem->category & GEM) && theItem->originDepth == tempItem->originDepth);
             tempItem = tempItem->nextItem);
        return (tempItem ? true : false);
    } else if (!(theItem->quiverNumber)) {
        return false;
    } else {
        for (tempItem = packItems->nextItem;
             tempItem != NULL && tempItem->quiverNumber != theItem->quiverNumber;
             tempItem = tempItem->nextItem);
        return (tempItem ? true : false);
    }
}

void removeItemAt(pos loc) {
    pmapAt(loc)->flags &= ~HAS_ITEM;

    if (cellHasTMFlag(loc, TM_PROMOTES_ON_ITEM_PICKUP)) {
        for (int layer = 0; layer < NUMBER_TERRAIN_LAYERS; layer++) {
            if (tileCatalog[pmapAt(loc)->layers[layer]].mechFlags & TM_PROMOTES_ON_ITEM_PICKUP) {
                promoteTile(loc.x, loc.y, layer, false);
            }
        }
    }
}

// adds the item at (x,y) to the pack
void pickUpItemAt(pos loc) {
    item *theItem;
    creature *monst;
    char buf[COLS * 3], buf2[COLS * 3];
    short guardianX, guardianY;

    rogue.disturbed = true;

    // find the item
    theItem = itemAtLoc(loc);

    if (!theItem) {
        message("Ошибка: здесь должен быть предмет, но его нет.", REQUIRE_ACKNOWLEDGMENT);
        return;
    }

    if ((theItem->flags & ITEM_KIND_AUTO_ID)
        && tableForItemCategory(theItem->category)
        && !(tableForItemCategory(theItem->category)[theItem->kind].identified)) {

        identifyItemKind(theItem);
    }

    if ((theItem->category & WAND)
        && wandTable[theItem->kind].identified
        && wandTable[theItem->kind].range.lowerBound == wandTable[theItem->kind].range.upperBound) {

        theItem->flags |= ITEM_IDENTIFIED;
    }

    if (numberOfItemsInPack() < MAX_PACK_ITEMS || (theItem->category & GOLD) || itemWillStackWithPack(theItem)) {
        // remove from floor chain
        pmapAt(loc)->flags &= ~ITEM_DETECTED;

        if (!removeItemFromChain(theItem, floorItems)) {
            brogueAssert(false);
        }

        if (theItem->category & GOLD) {
            rogue.gold += theItem->quantity;
            rogue.featRecord[FEAT_TONE] = false;
            sprintf(buf, "ты нашёл %i %s.", theItem->quantity,
                    ruPluralWord(theItem->quantity, "золотую монету", "золотые монеты", "золотых монет"));
            messageWithColor(buf, &itemMessageColor, 0);
            deleteItem(theItem);
            removeItemAt(loc); // triggers tiles with T_PROMOTES_ON_ITEM_PICKUP
            return;
        }

        if ((theItem->category & AMULET) && numberOfMatchingPackItems(AMULET, 0, 0, false)) {
            message("у тебя уже есть Амулет Йендора.", 0);
            deleteItem(theItem);
            return;
        }

        theItem = addItemToPack(theItem);

        itemName(theItem, buf2, true, true, NULL); // include suffix, article

        sprintf(buf, "теперь у тебя есть %s (%c).", buf2, theItem->inventoryLetter);
        messageWithColor(buf, &itemMessageColor, 0);

        removeItemAt(loc); // triggers tiles with T_PROMOTES_ON_ITEM_PICKUP

        if ((theItem->category & AMULET)
            && !(rogue.yendorWarden)) {
            // Identify the amulet guardian, or generate one if there isn't one.
            for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
                creature *monst = nextCreature(&it);
                if (monst->info.monsterID == MK_WARDEN_OF_YENDOR) {
                    rogue.yendorWarden = monst;
                    break;
                }
            }
            if (!rogue.yendorWarden) {
                getRandomMonsterSpawnLocation(&guardianX, &guardianY);
                monst = generateMonster(MK_WARDEN_OF_YENDOR, false, false);
                monst->loc.x = guardianX;
                monst->loc.y = guardianY;
                pmap[guardianX][guardianY].flags |= HAS_MONSTER;
                rogue.yendorWarden = monst;
            }
        }
    } else {
        theItem->flags |= ITEM_PLAYER_AVOIDS; // explore shouldn't try to pick it up more than once.
        itemNameCase(theItem, buf2, false, true, NULL, RU_GEN); // include article
        sprintf(buf, "В рюкзаке нет места для %s.", buf2);
        messageWithColor(buf, &badMessageColor, 0);
    }
}

static void conflateItemCharacteristics(item *newItem, item *oldItem) {

    // let magic detection and other flags propagate to the new stack...
    newItem->flags |= (oldItem->flags & (ITEM_MAGIC_DETECTED | ITEM_IDENTIFIED | ITEM_PROTECTED | ITEM_RUNIC
                                         | ITEM_RUNIC_HINTED | ITEM_CAN_BE_IDENTIFIED | ITEM_MAX_CHARGES_KNOWN));

    // keep the higher enchantment and lower strength requirement...
    if (oldItem->enchant1 > newItem->enchant1) {
        newItem->enchant1 = oldItem->enchant1;
    }
    if (oldItem->strengthRequired < newItem->strengthRequired) {
        newItem->strengthRequired = oldItem->strengthRequired;
    }
    // Keep track of origin depth only if every item in the stack has the same origin depth.
    if (oldItem->originDepth <= 0 || newItem->originDepth != oldItem->originDepth) {
        newItem->originDepth = 0;
    }
}

static void stackItems(item *newItem, item *oldItem) {
    //Increment the quantity of the old item...
    newItem->quantity += oldItem->quantity;

    // ...conflate attributes...
    conflateItemCharacteristics(newItem, oldItem);

    // ...and delete the new item.
    deleteItem(oldItem);
}

static boolean inventoryLetterAvailable(char proposedLetter) {
    item *theItem;
    if (proposedLetter >= 'a'
        && proposedLetter <= 'z') {

        for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
            if (theItem->inventoryLetter == proposedLetter) {
                return false;
            }
        }
        return true;
    }
    return false;
}

item *addItemToPack(item *theItem) {
    item *previousItem, *tempItem;
    char itemLetter;

    // Can the item stack with another in the inventory?
    if (theItem->category & (FOOD|POTION|SCROLL|GEM)) {
        for (tempItem = packItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
            if (theItem->category == tempItem->category
                && theItem->kind == tempItem->kind
                && (!(theItem->category & GEM) || theItem->originDepth == tempItem->originDepth)) {

                // We found a match!
                stackItems(tempItem, theItem);

                // Pass back the incremented (old) item. No need to add it to the pack since it's already there.
                return tempItem;
            }
        }
    } else if (theItem->category & WEAPON && theItem->quiverNumber > 0) {
        for (tempItem = packItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
            if (theItem->category == tempItem->category && theItem->kind == tempItem->kind
                && theItem->quiverNumber == tempItem->quiverNumber) {
                // We found a match!
                stackItems(tempItem, theItem);

                // Pass back the incremented (old) item. No need to add it to the pack since it's already there.
                return tempItem;
            }
        }
    }

    // assign a reference letter to the item
    if (!inventoryLetterAvailable(theItem->inventoryLetter)) {
        itemLetter = nextAvailableInventoryCharacter();
        if (itemLetter) {
            theItem->inventoryLetter = itemLetter;
        }
    }

    // insert at proper place in pack chain
    for (previousItem = packItems;
         previousItem->nextItem != NULL && previousItem->nextItem->category <= theItem->category;
         previousItem = previousItem->nextItem);
    theItem->nextItem = previousItem->nextItem;
    previousItem->nextItem = theItem;

    return theItem;
}

short numberOfItemsInPack(void) {
    short theCount = 0;
    item *theItem;
    for(theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        theCount += (theItem->category & (WEAPON | GEM) ? 1 : theItem->quantity);
    }
    return theCount;
}

char nextAvailableInventoryCharacter(void) {
    boolean charTaken[26];
    short i;
    item *theItem;
    char c;
    for(i=0; i<26; i++) {
        charTaken[i] = false;
    }
    for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        c = theItem->inventoryLetter;
        if (c >= 'a' && c <= 'z') {
            charTaken[c - 'a'] = true;
        }
    }
    for(i=0; i<26; i++) {
        if (!charTaken[i]) {
            return ('a' + i);
        }
    }
    return 0;
}

void checkForDisenchantment(item *theItem) {
    char buf[COLS], buf2[COLS];

    if ((theItem->flags & ITEM_RUNIC)
        && (((theItem->category & WEAPON) && theItem->enchant2 < NUMBER_GOOD_WEAPON_ENCHANT_KINDS) || ((theItem->category & ARMOR) && theItem->enchant2 < NUMBER_GOOD_ARMOR_ENCHANT_KINDS))
        && theItem->enchant1 <= 0) {

        theItem->enchant2 = 0;
        theItem->flags &= ~(ITEM_RUNIC | ITEM_RUNIC_HINTED | ITEM_RUNIC_IDENTIFIED);

        if (theItem->flags & ITEM_IDENTIFIED) {
            identify(theItem);
            itemNameCase(theItem, buf2, false, false, NULL, RU_PRE);
            sprintf(buf, "руны на %s %s угасают.", itemYour(theItem, RU_PRE), buf2);
            messageWithColor(buf, &itemMessageColor, 0);
        }
    }
    if (theItem->flags & ITEM_CURSED
        && theItem->enchant1 >= 0) {

        theItem->flags &= ~ITEM_CURSED;
    }
}

static boolean itemIsSwappable(const item *theItem) {
    if ((theItem->category & CAN_BE_SWAPPED)
        && theItem->quiverNumber == 0) {

        return true;
    } else {
        return false;
    }
}

static void swapItemToEnchantLevel(item *theItem, short newEnchant, boolean enchantmentKnown) {
    short x, y, charmPercent;
    char buf1[COLS * 3], buf2[COLS * 3];

    if ((theItem->category & STAFF) && newEnchant < 2
        || (theItem->category & CHARM) && newEnchant < 1
        || (theItem->category & WAND) && newEnchant < 0) {

        itemName(theItem, buf1, false, true, NULL);
        sprintf(buf2, "%s не выдержива%s напряжения и разлета%s вдребезги!",
                buf1,
                itemEnding(theItem, "ет", "ет", "ет", "ют"),
                itemEnding(theItem, "ется", "ется", "ется", "ются"));
        x = theItem->loc.x;
        y = theItem->loc.y;
        removeItemFromChain(theItem, floorItems);
        pmap[x][y].flags &= ~(HAS_ITEM | ITEM_DETECTED);
        if (pmap[x][y].flags & (ANY_KIND_OF_VISIBLE | DISCOVERED | ITEM_DETECTED)) {
            refreshDungeonCell((pos){ x, y });
        }
        if (playerCanSee(x, y)) {
            messageWithColor(buf2, &itemMessageColor, 0);
        }
    } else {
        if ((theItem->category & STAFF)
            && theItem->charges > newEnchant) {

            theItem->charges = newEnchant;
        }
        if (theItem->category & CHARM) {
            charmPercent = theItem->charges * 100 / charmRechargeDelay(theItem->kind, theItem->enchant1);
            theItem->charges = charmPercent * charmRechargeDelay(theItem->kind, newEnchant) / 100;
        }
        if (enchantmentKnown) {
            if (theItem->category & STAFF) {
                theItem->flags |= ITEM_MAX_CHARGES_KNOWN;
            }
            theItem->flags |= ITEM_IDENTIFIED;
        } else {
            theItem->flags &= ~(ITEM_MAX_CHARGES_KNOWN | ITEM_IDENTIFIED);
            theItem->flags |= ITEM_CAN_BE_IDENTIFIED;
            if (theItem->category & WEAPON) {
                theItem->charges = gameConst->weaponKillsToAutoID; // kill this many enemies to auto-identify
            } else if (theItem->category & ARMOR) {
                theItem->charges = gameConst->armorDelayToAutoID; // this many turns until it reveals its enchants and whether runic
            } else if (theItem->category & RING) {
                theItem->charges = gameConst->ringDelayToAutoID; // how many turns of being worn until it auto-identifies
            }
        }
        if (theItem->category & WAND) {
            theItem->charges = newEnchant;
        } else {
            theItem->enchant1 = newEnchant;
        }
        checkForDisenchantment(theItem);
    }
}

static boolean enchantLevelKnown(const item *theItem) {
    if ((theItem->category & STAFF)
        && (theItem->flags & ITEM_MAX_CHARGES_KNOWN)) {

        return true;
    } else {
        return (theItem->flags & ITEM_IDENTIFIED);
    }
}

static short effectiveEnchantLevel(const item *theItem) {
    if (theItem->category & WAND) {
        return theItem->charges;
    } else {
        return theItem->enchant1;
    }
}

static boolean swapItemEnchants(const short machineNumber) {
    item *lockedItem, *tempItem;
    short i, j, oldEnchant;
    boolean enchantmentKnown;

    lockedItem = NULL;
    for (i = 0; i < DCOLS; i++) {
        for (j = 0; j < DROWS; j++) {
            tempItem = itemAtLoc((pos){ i, j });
            if (tempItem
                && pmap[i][j].machineNumber == machineNumber
                && cellHasTMFlag((pos){ i, j }, TM_SWAP_ENCHANTS_ACTIVATION)
                && itemIsSwappable(tempItem)) {

                if (lockedItem) {
                    if (effectiveEnchantLevel(lockedItem) != effectiveEnchantLevel(tempItem)) {
                        // Presto change-o!
                        oldEnchant = effectiveEnchantLevel(lockedItem);
                        enchantmentKnown = enchantLevelKnown(lockedItem);
                        swapItemToEnchantLevel(lockedItem, effectiveEnchantLevel(tempItem), enchantLevelKnown(tempItem));
                        swapItemToEnchantLevel(tempItem, oldEnchant, enchantmentKnown);
                        return true;
                    }
                } else {
                    lockedItem = tempItem;
                }
            }
        }
    }
    return false;
}

void teleportFloorItem(item *theItem) {
    pos loc = theItem->loc;
    removeItemAt(loc);
    pmapAt(loc)->flags &= ~(HAS_ITEM | ITEM_DETECTED);
    placeItemAt(theItem, INVALID_POS); // Picks a random location to place the item
    if (theItem != NULL) refreshDungeonCell(theItem->loc); // Draw at new location
}

void updateFloorItems(void) {
    short x, y;
    char buf[DCOLS*3], buf2[DCOLS*3];
    enum dungeonLayers layer;
    item *theItem, *nextItem;

    for (theItem=floorItems->nextItem; theItem != NULL; theItem = nextItem) {
        nextItem = theItem->nextItem;
        x = theItem->loc.x;
        y = theItem->loc.y;
        if (rogue.absoluteTurnNumber < theItem->spawnTurnNumber) {
            // we are simulating an earlier turn than when the item fell into this level... let's not touch it yet
            continue;
        }
        if (cellHasTerrainFlag((pos){ x, y }, T_AUTO_DESCENT)) {
            if (playerCanSeeOrSense(x, y)) {
                itemName(theItem, buf, false, false, NULL);
                sprintf(buf2, "%s исчеза%s из виду!", buf, itemEnding(theItem, "ет", "ет", "ет", "ют"));
                if ((theItem->category == AMULET) || (theItem->category == GEM) 
                    && rogue.depthLevel == gameConst->deepestLevel) {
                    sprintf(buf2, "Странная сила отвергает твою добычу.");
                }
                messageWithColor(buf2, &itemMessageColor, 0);
            }
            if (playerCanSee(x, y)) {
                discover(x, y);
            }

            // Remove from item chain.
            removeItemFromChain(theItem, floorItems);
            pmap[x][y].flags &= ~(HAS_ITEM | ITEM_DETECTED);

            if ((theItem->category == GEM || theItem->category == AMULET)
                && rogue.depthLevel == gameConst->deepestLevel) {
                teleportFloorItem(theItem);
            } else if (theItem->category == POTION || rogue.depthLevel == gameConst->deepestLevel) {
                // Potions don't survive the fall.
                deleteItem(theItem);
            } else {
                // Add to next level's chain.
                theItem->flags |= ITEM_PREPLACED;
                theItem->spawnTurnNumber = rogue.absoluteTurnNumber;
                theItem->nextItem = levels[rogue.depthLevel-1 + 1].items;
                levels[rogue.depthLevel-1 + 1].items = theItem;
            }
            refreshDungeonCell((pos){ x, y });
            continue;
        }
        if ((cellHasTerrainFlag((pos){ x, y }, T_IS_FIRE) && (theItem->flags & ITEM_FLAMMABLE))
            || (cellHasTerrainFlag((pos){ x, y }, T_LAVA_INSTA_DEATH) && !(theItem->category & AMULET))) {

            burnItem(theItem);
            continue;
        }
        if (cellHasTerrainFlag((pos){ x, y }, T_MOVES_ITEMS)) {
            pos loc;
            getQualifyingLocNear(&loc, (pos){ x, y }, true, 0, (T_OBSTRUCTS_ITEMS | T_OBSTRUCTS_PASSABILITY), (HAS_ITEM), false, false);
            // To prevent items drifting through walls, they can only drift to an adjacent cell
            if (distanceBetween((pos){ x, y }, loc) == 1) {
                removeItemAt((pos){ x, y });
                pmapAt(loc)->flags |= HAS_ITEM;
                if (pmap[x][y].flags & ITEM_DETECTED) {
                    pmap[x][y].flags &= ~ITEM_DETECTED;
                    pmapAt(loc)->flags |= ITEM_DETECTED;
                }
                theItem->loc = loc;
                refreshDungeonCell((pos){ x, y });
                refreshDungeonCell(loc);
                continue;
            }
        }
        if (cellHasTMFlag((pos){ x, y }, TM_PROMOTES_ON_ITEM)) {
            for (layer = 0; layer < NUMBER_TERRAIN_LAYERS; layer++) {
                if (tileCatalog[pmap[x][y].layers[layer]].mechFlags & TM_PROMOTES_ON_ITEM) {
                    promoteTile(x, y, layer, false);
                }
            }
            continue;
        }
        if (pmap[x][y].machineNumber
            && pmap[x][y].machineNumber == pmapAt(player.loc)->machineNumber
            && (theItem->flags & ITEM_KIND_AUTO_ID)) {

            identifyItemKind(theItem);
        }
        if (cellHasTMFlag((pos){ x, y }, TM_SWAP_ENCHANTS_ACTIVATION)
            && pmap[x][y].machineNumber) {

            while (nextItem != NULL
                   && pmap[x][y].machineNumber == pmapAt(nextItem->loc)->machineNumber
                   && cellHasTMFlag(nextItem->loc, TM_SWAP_ENCHANTS_ACTIVATION)) {

                // Skip future items that are also swappable, so that we don't inadvertently
                // destroy the next item and then try to update it.
                nextItem = nextItem->nextItem;
            }

            if (!circuitBreakersPreventActivation(pmap[x][y].machineNumber)
                && swapItemEnchants(pmap[x][y].machineNumber)) {

                activateMachine(pmap[x][y].machineNumber);
            }
        }
    }
}

static boolean inscribeItem(item *theItem) {
    char itemText[30], buf[COLS * 3], nameOfItem[COLS * 3], oldInscription[COLS];

    strcpy(oldInscription, theItem->inscription);
    theItem->inscription[0] = '\0';
    itemName(theItem, nameOfItem, true, true, NULL);
    strcpy(theItem->inscription, oldInscription);

    sprintf(buf, "подписать: %s «", nameOfItem);
    if (getInputTextString(itemText, buf, min(29, DCOLS - strLenWithoutEscapes(buf) - 1), "", "»", TEXT_INPUT_NORMAL, false)) {
        strcpy(theItem->inscription, itemText);
        confirmMessages();
        itemName(theItem, nameOfItem, true, true, NULL);
        sprintf(buf, "это %s.", nameOfItem);
        messageWithColor(buf, &itemMessageColor, 0);
        return true;
    } else {
        confirmMessages();
        return false;
    }
}

boolean itemCanBeCalled(const item *theItem) {
    if (theItem->category & (WEAPON|ARMOR|SCROLL|RING|POTION|STAFF|WAND|CHARM)) {
        return true;
    } else if ((theItem->category & (POTION | SCROLL))
               && !tableForItemCategory(theItem->category)[theItem->kind].identified) {
        return true;
    } else {
        return false;
    }
}

void call(item *theItem) {
    char itemText[30], buf[COLS * 3];
    short c;
    unsigned char command[100];
    item *tempItem;

    c = 0;
    command[c++] = CALL_KEY;
    if (theItem == NULL) {
        // Need to gray out known potions and scrolls from inventory selection.
        // Hijack the "item can be identified" flag for this purpose,
        // and then reset it immediately afterward.
        for (tempItem = packItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
            if ((tempItem->category & (POTION | SCROLL))
                && tableForItemCategory(tempItem->category)[tempItem->kind].identified) {

                tempItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
            } else {
                tempItem->flags |= ITEM_CAN_BE_IDENTIFIED;
            }
        }
        theItem = promptForItemOfType((WEAPON|ARMOR|SCROLL|RING|POTION|STAFF|WAND|CHARM), ITEM_CAN_BE_IDENTIFIED, 0,
                                      KEYBOARD_LABELS ? "Назвать что? (a-z, shift - подробнее; <esc> - отмена)" : "Назвать что?",
                                      true);
        updateIdentifiableItems(); // Reset the flags.
    }
    if (theItem == NULL) {
        return;
    }

    command[c++] = theItem->inventoryLetter;

    confirmMessages();

    if ((theItem->flags & ITEM_IDENTIFIED) || theItem->category & (WEAPON|ARMOR|CHARM|FOOD|GOLD|AMULET|GEM)) {
        if (theItem->category & (WEAPON | ARMOR | CHARM | STAFF | WAND | RING)) {
            if (inscribeItem(theItem)) {
                command[c++] = '\0';
                strcat((char *) command, theItem->inscription);
                recordKeystrokeSequence(command);
                recordKeystroke(RETURN_KEY, false, false);
                considerFlushingBufferToFile();
            }
        } else {
            message("ты уже знаешь, что это.", 0);
        }
        return;
    }

    if (theItem->category & (WEAPON | ARMOR | STAFF | WAND | RING)) {
        if (tableForItemCategory(theItem->category)[theItem->kind].identified) {
            if (inscribeItem(theItem)) {
                command[c++] = '\0';
                strcat((char *) command, theItem->inscription);
                recordKeystrokeSequence(command);
                recordKeystroke(RETURN_KEY, false, false);
                considerFlushingBufferToFile();
            }
            return;
        } else if (confirm("Подписать только этот предмет, а не все такие же?", true)) {
            command[c++] = 'y'; // y means yes, since the recording also needs to negotiate the above confirmation prompt.
            if (inscribeItem(theItem)) {
                command[c++] = '\0';
                strcat((char *) command, theItem->inscription);
                recordKeystrokeSequence(command);
                recordKeystroke(RETURN_KEY, false, false);
                considerFlushingBufferToFile();
            }
            return;
        } else {
            command[c++] = 'n'; // n means no
        }
    }

    if (tableForItemCategory(theItem->category)
        && !(tableForItemCategory(theItem->category)[theItem->kind].identified)) {

        if (getInputTextString(itemText, "назвать их: «", 29, "", "»", TEXT_INPUT_NORMAL, false)) {
            command[c++] = '\0';
            strcat((char *) command, itemText);
            recordKeystrokeSequence(command);
            recordKeystroke(RETURN_KEY, false, false);
            considerFlushingBufferToFile();
            if (itemText[0]) {
                strcpy(tableForItemCategory(theItem->category)[theItem->kind].callTitle, itemText);
                tableForItemCategory(theItem->category)[theItem->kind].called = true;
            } else {
                tableForItemCategory(theItem->category)[theItem->kind].callTitle[0] = '\0';
                tableForItemCategory(theItem->category)[theItem->kind].called = false;
            }
            confirmMessages();
            itemName(theItem, buf, false, true, NULL);
            messageWithColor(buf, &itemMessageColor, 0);
        }
    } else {
        message("ты уже знаешь, что это.", 0);
    }
}

// Russian: the nominative singular phrase that declines in an item's name ("зелье исцеления",
// "боевой молот"); adj gets the unidentified flavor adjective ("красный"), if any.
static const char *itemHeadPhrase(const item *theItem, char *phrase, const char **adj) {
    itemTable *table = tableForItemCategory(theItem->category);
    *adj = NULL;
    switch (theItem->category) {
        case FOOD:
            strcpy(phrase, theItem->kind == FRUIT ? "манго" : "паёк");
            break;
        case WEAPON:
        case ARMOR:
            strcpy(phrase, table[theItem->kind].name);
            break;
        case KEY:
            strcpy(phrase, keyTable[theItem->kind].name);
            break;
        case SCROLL:
        case POTION:
        case WAND:
        case STAFF:
        case RING:
        case CHARM:
            strcpy(phrase, theItem->category == SCROLL ? "свиток" : theItem->category == POTION ? "зелье"
                   : theItem->category == WAND ? "жезл" : theItem->category == STAFF ? "посох"
                   : theItem->category == RING ? "кольцо" : "оберег");
            if (theItem->category == CHARM || table[theItem->kind].identified || rogue.playbackOmniscience) {
                strcat(phrase, " ");
                strcat(phrase, table[theItem->kind].name);
            } else if (!table[theItem->kind].called && theItem->category != SCROLL) {
                *adj = table[theItem->kind].flavor;
            }
            break;
        case GOLD:
            strcpy(phrase, "золотая монета");
            break;
        case AMULET:
            strcpy(phrase, "Амулет Йендора");
            break;
        case GEM:
            strcpy(phrase, "светокамень");
            break;
        default:
            strcpy(phrase, "неизвестный предмет");
            break;
    }
    return phrase;
}

enum ruGender itemGender(const item *theItem) {
    char phrase[DCOLS * 2];
    const char *adj;
    return ruPhraseGender(itemHeadPhrase(theItem, phrase, &adj));
}

const char *itemEnding(const item *theItem, const char *masc, const char *fem, const char *neut, const char *plural) {
    const enum ruGender gender = itemGender(theItem);
    if (theItem->quantity > 1 || gender == RU_PLURAL) {
        return plural;
    }
    return gender == RU_MASC ? masc : gender == RU_FEM ? fem : neut;
}

const char *itemYour(const item *theItem, enum ruCase grammaticalCase) {
    return ruYourForm(itemGender(theItem), theItem->quantity > 1, grammaticalCase);
}

const char *itemOwn(const item *theItem, enum ruCase grammaticalCase) {
    return ruOwnForm(itemGender(theItem), theItem->quantity > 1, grammaticalCase);
}

void itemName(const item *theItem, char *root, boolean includeDetails, boolean includeArticle, const color *baseColor) {
    itemNameCase(theItem, root, includeDetails, includeArticle, baseColor, RU_NOM);
}

// Generates the item name, in the given case, and returns it in the "root" string.
// IncludeDetails governs things such as enchantment, charges, strength requirement, times used, etc.
// IncludeArticle governs the quantity: "5 дротиков" instead of "дротики".
// If baseColor is provided, then the suffix will be in gray, flavor portions of the item name (e.g. a "pink" potion,
//  a "sandalwood" staff, a "ruby" ring) will be in dark purple, and the Amulet of Yendor and lumenstones will be in yellow.
//  BaseColor itself will be the color that the name reverts to outside of these colored portions.
void itemNameCase(const item *theItem, char *root, boolean includeDetails, boolean includeArticle, const color *baseColor,
                  enum ruCase grammaticalCase) {
    char buf[DCOLS * 5], phrase[DCOLS * 2], declined[DCOLS * 3], prefix[20] = "", tail[DCOLS * 2] = "", runicName[60],
    grayEscapeSequence[5], purpleEscapeSequence[5], yellowEscapeSequence[5], baseEscapeSequence[5];
    const char *adj;
    color tempColor;
    ruForms forms;

    grayEscapeSequence[0] = '\0';
    purpleEscapeSequence[0] = '\0';
    yellowEscapeSequence[0] = '\0';
    baseEscapeSequence[0] = '\0';
    if (baseColor) {
        tempColor = backgroundMessageColor;
        applyColorMultiplier(&tempColor, baseColor); // To gray out the purple if necessary.
        encodeMessageColor(purpleEscapeSequence, 0, &tempColor);

        tempColor = gray;
        //applyColorMultiplier(&tempColor, baseColor);
        encodeMessageColor(grayEscapeSequence, 0, &tempColor);

        tempColor = itemMessageColor;
        applyColorMultiplier(&tempColor, baseColor);
        encodeMessageColor(yellowEscapeSequence, 0, &tempColor);

        encodeMessageColor(baseEscapeSequence, 0, baseColor);
    }

    itemHeadPhrase(theItem, phrase, &adj);
    ruCountForms(theItem->quantity, includeArticle, grammaticalCase, &forms);
    ruPhrase(declined, purpleEscapeSequence, adj, baseEscapeSequence, phrase, &forms);

    itemTable *table = tableForItemCategory(theItem->category);
    if ((theItem->category & (SCROLL | POTION | WAND | STAFF | RING))
        && !table[theItem->kind].identified && !rogue.playbackOmniscience) {

        if (table[theItem->kind].called) {
            sprintf(tail, " с пометкой %s«%s»%s", purpleEscapeSequence, table[theItem->kind].callTitle, baseEscapeSequence);
        } else if (theItem->category == SCROLL) {
            sprintf(tail, " с надписью %s«%s»%s", purpleEscapeSequence, table[theItem->kind].flavor, baseEscapeSequence);
        }
    }

    switch (theItem -> category) {
        case WEAPON:
            if (includeDetails) {
                if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                    sprintf(prefix, "%s%i ", (theItem->enchant1 < 0 ? "" : "+"), theItem->enchant1);
                }
                if (theItem->flags & ITEM_RUNIC) {
                    if ((theItem->flags & ITEM_RUNIC_IDENTIFIED) || rogue.playbackOmniscience) {
                        itemRunicName(theItem, runicName);
                        sprintf(tail + strlen(tail), " %s%s", runicName, grayEscapeSequence);
                    } else if (theItem->flags & (ITEM_IDENTIFIED | ITEM_RUNIC_HINTED)) {
                        sprintf(tail + strlen(tail), "%s (неизвестная руна)", grayEscapeSequence);
                    }
                }
                sprintf(tail + strlen(tail), "%s <%i>", grayEscapeSequence, theItem->strengthRequired);
            }
            break;
        case ARMOR:
            if (includeDetails) {
                if ((theItem->flags & ITEM_RUNIC)
                    && ((theItem->flags & ITEM_RUNIC_IDENTIFIED)
                        || rogue.playbackOmniscience)) {
                    itemRunicName(theItem, runicName);
                    sprintf(tail + strlen(tail), " %s%s", runicName, grayEscapeSequence);
                }

                if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                    sprintf(prefix, "%s%i ", (theItem->enchant1 < 0 ? "" : "+"), theItem->enchant1);
                    sprintf(tail + strlen(tail), "%s [%i]<%i>",
                            grayEscapeSequence,
                            theItem->armor/10 + theItem->enchant1,
                            theItem->strengthRequired);
                } else {
                    sprintf(tail + strlen(tail), "%s <%i>", grayEscapeSequence, theItem->strengthRequired);
                }

                if ((theItem->flags & ITEM_RUNIC)
                    && (theItem->flags & (ITEM_IDENTIFIED | ITEM_RUNIC_HINTED))
                    && !(theItem->flags & ITEM_RUNIC_IDENTIFIED)
                    && !rogue.playbackOmniscience) {
                    strcat(tail, " (неизвестная руна)");
                }
            }
            break;
        case WAND:
            if (includeDetails) {
                if (theItem->flags & (ITEM_IDENTIFIED | ITEM_MAX_CHARGES_KNOWN) || rogue.playbackOmniscience) {
                    sprintf(tail + strlen(tail), "%s [%i]", grayEscapeSequence, theItem->charges);
                } else if (theItem->enchant2 > 2) {
                    sprintf(tail + strlen(tail), "%s (использован %i %s)", grayEscapeSequence, theItem->enchant2,
                            ruPluralWord(theItem->enchant2, "раз", "раза", "раз"));
                } else if (theItem->enchant2) {
                    sprintf(tail + strlen(tail), "%s (использован %s)", grayEscapeSequence,
                            (theItem->enchant2 == 2 ? "дважды" : "один раз"));
                }
            }
            break;
        case STAFF:
            if (includeDetails) {
                if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                    sprintf(tail + strlen(tail), "%s [%i/%i]", grayEscapeSequence, theItem->charges, theItem->enchant1);
                } else if (theItem->flags & ITEM_MAX_CHARGES_KNOWN) {
                    sprintf(tail + strlen(tail), "%s [?/%i]", grayEscapeSequence, theItem->enchant1);
                }
            }
            break;
        case RING:
            if (includeDetails && ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience)) {
                sprintf(prefix, "%s%i ", (theItem->enchant1 < 0 ? "" : "+"), theItem->enchant1);
            }
            break;
        case CHARM:
            if (includeDetails) {
                sprintf(prefix, "%s%i ", (theItem->enchant1 < 0 ? "" : "+"), theItem->enchant1);

                if (theItem->charges) {
                    sprintf(tail + strlen(tail), " %s(%i%%)",
                            grayEscapeSequence,
                            (charmRechargeDelay(theItem->kind, theItem->enchant1) - theItem->charges) * 100 / charmRechargeDelay(theItem->kind, theItem->enchant1));
                } else {
                    strcat(tail, grayEscapeSequence);
                    strcat(tail, " (готов)");
                }
            }
            break;
        case AMULET:
            sprintf(buf, "%s%s%s", yellowEscapeSequence, declined, baseEscapeSequence);
            strcpy(declined, buf);
            break;
        case GEM:
            sprintf(buf, "%s%s%s", yellowEscapeSequence, declined, baseEscapeSequence);
            strcpy(declined, buf);
            sprintf(tail, " с глубины %i", theItem->originDepth);
            break;
        case KEY:
            if (includeDetails && theItem->originDepth > 0 && theItem->originDepth != rogue.depthLevel) {
                sprintf(tail, "%s с глубины %i", grayEscapeSequence, theItem->originDepth);
            }
            break;
        default:
            break;
    }

    root[0] = '\0';
    if (includeArticle && theItem->quantity > 1) {
        sprintf(root, "%i ", theItem->quantity);
    }
    strcat(root, prefix);
    strcat(root, declined);
    strcat(root, tail);

    if (includeDetails && theItem->inscription[0]) {
        sprintf(buf, "%s %s«%s»", root, grayEscapeSequence, theItem->inscription);
        strcpy(root, buf);
    }
    return;
}

void itemKindName(const item *theItem, char *kindName) {

    // use lookup table for randomly generated items with more than one kind per category
    if (theItem->category & (ARMOR | CHARM | FOOD | POTION | RING | SCROLL | STAFF | WAND | WEAPON)) {
        strcpy(kindName, tableForItemCategory(theItem->category)[theItem->kind].name);
    } else {
        switch (theItem->category) {
            case KEY:
                strcpy(kindName, keyTable[theItem->kind].name); //keys are not randomly generated but have a lookup table
                break;
            // these items have only one kind per category and no lookup table
            case GOLD:
                strcpy(kindName, "золотые монеты");
                break;
            case AMULET:
                strcpy(kindName, "Амулет Йендора");
                break;
            case GEM:
                strcpy(kindName, "светокамень");
                break;
            default:
                strcpy(kindName, "неизвестно");
                break;
        }
    }
}

// Russian: "истребления гоблинов" (weapon of slaying), "защиты от гоблинов" (armor of immunity).
void itemRunicName(const item *theItem, char *runicName) {
    if (theItem->flags & ITEM_RUNIC) {
        const char *runic = (theItem->category == WEAPON ? weaponRunicNames : armorRunicNames)[theItem->enchant2];
        if ((theItem->category == ARMOR && theItem->enchant2 == A_IMMUNITY)
        || (theItem->category == WEAPON && theItem->enchant2 == W_SLAYING)) {
            sprintf(runicName, "%s %s%s", runic, (theItem->category == ARMOR ? "от " : ""),
                    monsterClassCatalog[theItem->vorpalEnemy].name);
        } else if (theItem->category & (WEAPON | ARMOR)) {
            strcpy(runicName, runic);
        }
    }
}

static int enchantMagnitude(void) {
    return tableForItemCategory(SCROLL)[SCROLL_ENCHANTING].power;
}

itemTable *tableForItemCategory(enum itemCategory theCat) {
    switch (theCat) {
        case FOOD:
            return foodTable;
        case WEAPON:
            return weaponTable;
        case ARMOR:
            return armorTable;
        case POTION:
            return potionTable;
        case SCROLL:
            return scrollTable;
        case RING:
            return ringTable;
        case WAND:
            return wandTable;
        case STAFF:
            return staffTable;
        case CHARM:
            return charmTable;
        default:
            return NULL;
    }
}

boolean isVowelish(char *theChar) {
    short i;

    while (*theChar == COLOR_ESCAPE) {
        theChar += 4;
    }
    char str[30];
    strncpy(str, theChar, 30);
    str[29] = '\0';
    for (i = 0; i < 29; i++) {
        upperCase(&(str[i]));
    }
    if (stringsMatch(str, "UNI")        // Words that start with "uni" aren't treated like vowels; e.g., "a" unicorn.
        || stringsMatch(str, "EU")) {   // Words that start with "eu" aren't treated like vowels; e.g., "a" eucalpytus staff.

        return false;
    } else {
        return (str[0] == 'A'
                || str[0] == 'E'
                || str[0] == 'I'
                || str[0] == 'O'
                || str[0] == 'U');
    }
}

static fixpt enchantIncrement(const item *theItem) {
    if (theItem->category & (WEAPON | ARMOR)) {
        if (theItem->strengthRequired == 0) {
            return FP_FACTOR;
        } else if (rogue.strength - player.weaknessAmount < theItem->strengthRequired) {
            return FP_FACTOR * 35 / 10;
        } else {
            return FP_FACTOR * 125 / 100;
        }
    } else {
        return FP_FACTOR;
    }
}

boolean itemIsCarried(const item *theItem) {
    item *tempItem;

    for (tempItem = packItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
        if (tempItem == theItem) {
            return true;
        }
    }
    return false;
}

static short effectiveRingEnchant(const item *theItem) {
    if (theItem->category != RING) {
        return 0;
    }
    if (theItem->flags & ITEM_IDENTIFIED) {
        return theItem->enchant1;
    } else {
        return min(theItem->enchant1, theItem->timesEnchanted + 1);
    }
}

static short apparentRingBonus(const enum ringKind kind) {
    item *rings[2] = {rogue.ringLeft, rogue.ringRight}, *ring;
    short retval = 0;
    short i;

    if (ringTable[kind].identified) {
        for (i = 0; i < 2; i++) {
            ring = rings[i];
            if (ring && ring->kind == kind) {
                retval += effectiveRingEnchant(ring);
            }
        }
    }
    return retval;
}

/// @brief Checks if there are any acidic monsters in a monster class
/// @param classID The monster class
/// @return True if the monster class has an acidic monster
static boolean monsterClassHasAcidicMonster(const short classID) {

    for (int i = 0; monsterClassCatalog[classID].memberList[i] != 0; i++) {
        if (monsterCatalog[monsterClassCatalog[classID].memberList[i]].flags & MONST_DEFEND_DEGRADE_WEAPON) {
            return true;
        }
    }
    return false;
}

// "ход/хода/ходов" after a number in the accusative: "на 5 ходов", "за 2 хода".
static const char *turnsWord(long long n) {
    return ruPluralWord((int) (n % 1000), "ход", "хода", "ходов");
}

// After "до", "в течение", "не больше": "до 1 хода", "до 5 ходов".
static const char *turnsGenWord(long long n) {
    return ruPluralWord((int) (n % 1000), "хода", "ходов", "ходов");
}

static const char *spacesGenWord(long long n) {
    return ruPluralWord((int) (n % 1000), "клетки", "клеток", "клеток");
}

static const char *chargesWord(long long n) {
    return ruPluralWord((int) (n % 1000), "заряд", "заряда", "зарядов");
}

// "3 призрачных кинжала": the spectral copies a weapon of multiplicity summons.
static void spectralImages(char *out, const item *theItem, int count) {
    char phrase[COLS * 2];
    ruForms forms;
    ruCountForms(count, true, RU_NOM, &forms);
    ruPhrase(phrase, "", "призрачный", "", tableForItemCategory(theItem->category)[theItem->kind].name, &forms);
    sprintf(out, "%i %s", count, phrase);
}

void itemDetails(char *buf, const item *theItem) {
    char buf2[1000], buf3[1000], theName[500], theNameAcc[500], theNameGen[500], theNamePre[500], capName[500],
        goodColorEscape[20], badColorEscape[20], whiteColorEscape[20];
    boolean singular, carried;
    fixpt enchant;
    fixpt currentDamage, newDamage;
    short nextLevelState = 0, new, current, accuracyChange, damageChange;
    unsigned long turnsSinceLatestUse;
    const char weaponRunicEffectDescriptions[NUMBER_WEAPON_RUNIC_KINDS][DCOLS] = {
        "время остановится, и ты сделаешь лишний ход",
        "враг мгновенно погибнет",
        "враг будет парализован",
        "[multiplicity]", // never used
        "враг будет замедлен",
        "враг впадёт в помрачение",
        "врага отбросит",
        "[slaying]", // never used
        "враг исцелится",
        "у врага появится двойник"
    };

    goodColorEscape[0] = badColorEscape[0] = whiteColorEscape[0] = '\0';
    encodeMessageColor(goodColorEscape, 0, &goodMessageColor);
    encodeMessageColor(badColorEscape, 0, &badMessageColor);
    encodeMessageColor(whiteColorEscape, 0, &white);

    singular = (theItem->quantity == 1 ? true : false);
    carried = itemIsCarried(theItem);

    // Name
    itemName(theItem, theName, true, true, NULL);
    buf[0] = '\0';
    encodeMessageColor(buf, 0, &itemMessageColor);
    upperCase(theName);
    strcat(buf, theName);
    if (carried) {
        sprintf(buf2, " (%c)", theItem->inventoryLetter);
        strcat(buf, buf2);
    }
    encodeMessageColor(buf, strlen(buf), &white);
    strcat(buf, "\n\n");

    enchant = netEnchant(theItem);

    itemName(theItem, theName, false, false, NULL);
    itemNameCase(theItem, theNameAcc, false, false, NULL, RU_ACC);
    itemNameCase(theItem, theNameGen, false, false, NULL, RU_GEN);
    itemNameCase(theItem, theNamePre, false, false, NULL, RU_PRE);
    strcpy(capName, theName);
    upperCase(capName);
    const char *pronounAcc = itemEnding(theItem, "его", "её", "его", "их");

    // introductory text
    if (tableForItemCategory(theItem->category)
        && (tableForItemCategory(theItem->category)[theItem->kind].identified || rogue.playbackOmniscience)) {

        strcat(buf, tableForItemCategory(theItem->category)[theItem->kind].description);

        if (theItem->category == POTION && theItem->kind == POTION_LIFE) {
            sprintf(buf2, "\n\nОно увеличит твоё максимальное здоровье на %s%i%%%s.",
                    goodColorEscape,
                    (player.info.maxHP + 10) * 100 / player.info.maxHP - 100,
                    whiteColorEscape);
            strcat(buf, buf2);
        }
    } else {
        const char *flavor = tableForItemCategory(theItem->category) ? tableForItemCategory(theItem->category)[theItem->kind].flavor : "";
        ruForms forms;
        switch (theItem->category) {
            case POTION:
                ruCountForms(1, false, RU_NOM, &forms);
                ruPhrase(buf3, "", flavor, "", "жидкость", &forms);
                sprintf(buf2, "В %s переливается %s. Кто знает, что будет, если %s выпить или бросить?",
                        (singular ? "этой колбе" : "этих колбах"),
                        buf3,
                        (singular ? "её" : "их"));
                break;
            case SCROLL:
                sprintf(buf2, "%s покрыт%s неразборчивыми письменами и озаглавлен%s «%s». Кто знает, что будет, если прочесть %s вслух?",
                        (singular ? "Этот пергамент" : "Эти пергаменты"),
                        (singular ? "" : "ы"),
                        (singular ? "" : "ы"),
                        flavor,
                        (singular ? "его" : "их"));
                break;
            case STAFF:
                sprintf(buf2, "Этот узловатый %s посох тёплый на ощупь. Кто знает, что будет, если им воспользоваться?", flavor);
                break;
            case WAND:
                sprintf(buf2, "Этот тонкий %s жезл тёплый на ощупь. Кто знает, что будет, если им воспользоваться?", flavor);
                break;
            case RING:
                ruCountForms(1, false, RU_INS, &forms);
                ruPhrase(buf3, "", flavor, "", "камень", &forms);
                sprintf(buf2, "Это металлическое кольцо украшено %s, мерцающим во тьме. Кто знает, что будет, если его надеть? ", buf3);
                break;
            case CHARM: // Should never be displayed.
                strcpy(buf2, "Какой загадочный оберег!");
                break;
            case AMULET:
                strcpy(buf2, "Об этом загадочном золотом амулете слагают легенды, и легионы искателей приключений сгинули в погоне за ним. Несметные богатства ждут того, кому хватит умения и честолюбия вынести его на белый свет.");
                break;
            case GEM:
                sprintf(buf2, "Под поверхностью %s кружатся и мерцают слабые золотые огоньки. Говорят, светокамни таят загадочные свойства невиданной силы, но для тебя они значат одно: богатство.",
                        (singular ? "камня" : "камней"));
                break;
            case KEY:
                strcpy(buf2, keyTable[theItem->kind].description);
                break;
            case GOLD:
                sprintf(buf2, "Горка из %i %s.", theItem->quantity,
                        ruPluralWord(theItem->quantity, "блестящей золотой монеты", "блестящих золотых монет", "блестящих золотых монет"));
                break;
            default:
                break;
        }
        strcat(buf, buf2);
    }

    if (carried && theItem->originDepth > 0) {
        sprintf(buf2, " (Ты нашёл %s%s на глубине %i.) ",
            pronounAcc,
            // items in an item-choice vault are "keys", but are not a KEY
            // we ignore any actual KEY, as those might not be on an altar
            theItem->flags & ITEM_IS_KEY && !(theItem->category & KEY)
                ? " в хранилище" : "",
            theItem->originDepth
        );
        strcat(buf, buf2);
    }

    // detailed description
    switch (theItem->category) {

        case FOOD:
            ruPhraseCase(buf3, foodTable[theItem->kind].name, RU_ACC);
            sprintf(buf2, "\n\nТы %sдостаточно голоден, чтобы съесть %s с полным удовольствием.",
                    ((STOMACH_SIZE - player.status[STATUS_NUTRITION]) >= foodTable[theItem->kind].power ? "" : "ещё не"),
                    buf3);
            strcat(buf, buf2);
            break;

        case WEAPON:
        case ARMOR:
            // enchanted? strength modifier?
            if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                if (theItem->enchant1) {
                    if (theItem->enchant1 > 0) {
                        sprintf(buf2, "\n\n%s облада%s врождённым зачарованием %s+%i%s",
                                capName,
                                itemEnding(theItem, "ет", "ет", "ет", "ют"),
                                goodColorEscape,
                                theItem->enchant1,
                                whiteColorEscape);
                    } else {
                        sprintf(buf2, "\n\n%s облада%s врождённым изъяном %s%i%s",
                                capName,
                                itemEnding(theItem, "ет", "ет", "ет", "ют"),
                                badColorEscape,
                                theItem->enchant1,
                                whiteColorEscape);
                    }
                } else {
                    sprintf(buf2, "\n\n%s не облада%s врождённым зачарованием",
                            capName,
                            itemEnding(theItem, "ет", "ет", "ет", "ют"));
                }
                strcat(buf, buf2);
                if (strengthModifier(theItem)) {
                    sprintf(buf2, ", %s получа%s %s%s %s%+.2f%s за %s силы. ",
                            (theItem->enchant1 ? "и" : "но"),
                            itemEnding(theItem, "ет", "ет", "ет", "ют"),
                            (theItem->enchant1 && (theItem->enchant1 > 0) == (strengthModifier(theItem) > 0) ? "дополнительный " : ""),
                            (strengthModifier(theItem) > 0 ? "бонус" : "штраф"),
                            (strengthModifier(theItem) > 0 ? goodColorEscape : badColorEscape),
                            strengthModifier(theItem) / (double) FP_FACTOR,
                            whiteColorEscape,
                            (strengthModifier(theItem) > 0 ? "избыток" : "недостаток"));
                    strcat(buf, buf2);
                } else {
                    strcat(buf, ". ");
                }
            } else {
                if ((theItem->enchant1 > 0) && (theItem->flags & ITEM_MAGIC_DETECTED)) {
                    sprintf(buf2, "\n\nТы чувствуешь, как от %s исходит %sаура доброй магии%s. ",
                            theNameGen,
                            goodColorEscape,
                            whiteColorEscape);
                    strcat(buf, buf2);
                }
                if (strengthModifier(theItem)) {
                    sprintf(buf2, "\n\n%s %sполуча%s %s %s%+.2f%s за %s силы. ",
                            capName,
                            ((theItem->enchant1 > 0) && (theItem->flags & ITEM_MAGIC_DETECTED) ? "также " : ""),
                            itemEnding(theItem, "ет", "ет", "ет", "ют"),
                            (strengthModifier(theItem) > 0 ? "бонус" : "штраф"),
                            (strengthModifier(theItem) > 0 ? goodColorEscape : badColorEscape),
                            strengthModifier(theItem) / (double) FP_FACTOR,
                            whiteColorEscape,
                            (strengthModifier(theItem) > 0 ? "избыток" : "недостаток"));
                    strcat(buf, buf2);
                }
                // Is neither of the above two conditionals true? Add a space to compensate for the lack of a trailing space
                // in the item's description from the itemTable and the lack of a leading space in the next piece of text.
                if (!((theItem->enchant1 > 0 && (theItem->flags & ITEM_MAGIC_DETECTED)) || strengthModifier(theItem))) {
                    strcat(buf, " ");
                }

                if (theItem->category & WEAPON) {
                    sprintf(buf2, "Свойства откроются, когда ты одолеешь этим оружием %s%i %s. ",
                            (theItem->charges == gameConst->weaponKillsToAutoID ? "" : "ещё "),
                            theItem->charges,
                            ruPluralWord(theItem->charges, "врага", "врага", "врагов"));
                } else {
                    sprintf(buf2, "Свойства откроются, если проносить эту броню %s%i %s. ",
                            (theItem->charges == gameConst->armorDelayToAutoID ? "" : "ещё "),
                            theItem->charges,
                            turnsWord(theItem->charges));
                }
                strcat(buf, buf2);
            }

            // Display the known percentage by which the armor/weapon will increase/decrease accuracy/damage/defense if not already equipped.
            if (!(theItem->flags & ITEM_EQUIPPED) && (theItem->category & WEAPON)) {
                current = player.info.accuracy;
                if (rogue.weapon) {
                    currentDamage = (rogue.weapon->damage.lowerBound + rogue.weapon->damage.upperBound) * FP_FACTOR / 2;
                    if ((rogue.weapon->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                        current = current * accuracyFraction(netEnchant(rogue.weapon)) / FP_FACTOR;
                        currentDamage = currentDamage * damageFraction(netEnchant(rogue.weapon)) / FP_FACTOR;
                    } else {
                        current = current * accuracyFraction(strengthModifier(rogue.weapon)) / FP_FACTOR;
                        currentDamage = currentDamage * damageFraction(strengthModifier(rogue.weapon)) / FP_FACTOR;
                    }
                } else {
                    currentDamage = (player.info.damage.lowerBound + player.info.damage.upperBound) * FP_FACTOR / 2;
                }

                new = player.info.accuracy;
                newDamage = (theItem->damage.lowerBound + theItem->damage.upperBound) * FP_FACTOR / 2;
                if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                    new = new * accuracyFraction(netEnchant(theItem)) / FP_FACTOR;
                    newDamage = newDamage * damageFraction(netEnchant(theItem)) / FP_FACTOR;
                } else {
                    new = new * accuracyFraction(strengthModifier(theItem)) / FP_FACTOR;
                    newDamage = newDamage * damageFraction(strengthModifier(theItem)) / FP_FACTOR;
                }
                accuracyChange  = (new * 100 / current) - 100;
                damageChange    = (newDamage * 100 / currentDamage) - 100;
                sprintf(buf2, "Если взять в руки %s%s, твоя точность %s на %s%i%%%s, а урон %s на %s%i%%%s. ",
                        theNameAcc,
                        ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) ? "" : " (без учёта скрытых свойств)",
                        (((short) accuracyChange) < 0) ? "снизится" : "вырастет",
                        (((short) accuracyChange) < 0) ? badColorEscape : (accuracyChange > 0 ? goodColorEscape : ""),
                        abs((short) accuracyChange),
                        whiteColorEscape,
                        (((short) damageChange) < 0) ? "снизится" : "вырастет",
                        (((short) damageChange) < 0) ? badColorEscape : (damageChange > 0 ? goodColorEscape : ""),
                        abs((short) damageChange),
                        whiteColorEscape);
                strcat(buf, buf2);
            } else if (theItem->category & ARMOR) {
                float armorValue;

                if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                    armorValue = theItem->armor;
                    armorValue += 10 * netEnchant(theItem) / FP_FACTOR;
                    armorValue /= 10;
                } else {
                    armorValue = armorValueIfUnenchanted(theItem);
                }

                armorValue = max(0, armorValue);
                // If `armorValue` should end in 0.25 or 0.75, the last digit is truncated, so re-add it here.
                float armorValueFractionalPart = armorValue - floor(armorValue);
                if (fabs(armorValueFractionalPart - 0.2) < 1.0e-5 || fabs(armorValueFractionalPart - 0.7) < 1.0e-5) {
                    armorValue += 0.05;
                }

                if (theItem->flags & ITEM_EQUIPPED) {
                    sprintf(buf2, "Класс брони%s: %s%.2f%s. ",
                            ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) ? "" : " (без учёта скрытых свойств)",
                            armorValue > 0 ? goodColorEscape : badColorEscape,
                            armorValue,
                            whiteColorEscape);
                } else {
                    sprintf(buf2, "Если надеть %s%s, класс брони станет %s%.2f%s. ",
                            theNameAcc,
                            ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) ? "" : " (без учёта скрытых свойств)",
                            (armorValue > displayedArmorValue() ? goodColorEscape : (armorValue < displayedArmorValue() ? badColorEscape : whiteColorEscape)),
                            armorValue, whiteColorEscape);
                }
                strcat(buf, buf2);
            }

            // protected?
            if (theItem->flags & ITEM_PROTECTED) {
                sprintf(buf2, "%s%s не подда%s кислоте.%s ",
                        goodColorEscape,
                        capName,
                        itemEnding(theItem, "ётся", "ётся", "ётся", "ются"),
                        whiteColorEscape);
                strcat(buf, buf2);
            }

            // heavy armor?
            current = armorStealthAdjustment(rogue.armor);
            if ((theItem->category & ARMOR)
                && !(theItem->flags & ITEM_EQUIPPED)
                && (current != armorStealthAdjustment(theItem))) {

                new = armorStealthAdjustment(theItem);
                if (rogue.armor) {
                    new -= armorStealthAdjustment(rogue.armor);
                }
                sprintf(buf2, "Если надеть %s, радиус заметности %s%s на %i%s. ",
                        theNameAcc,
                        new > 0 ? badColorEscape : goodColorEscape,
                        new > 0 ? "вырастет" : "уменьшится",
                        abs(new),
                        whiteColorEscape);
                strcat(buf, buf2);
            }

            if (theItem->category & WEAPON) {

                // runic?
                if (theItem->flags & ITEM_RUNIC) {
                    if ((theItem->flags & ITEM_RUNIC_IDENTIFIED) || rogue.playbackOmniscience) {
                        sprintf(buf2, "\n\nНа %s светятся руны %s. ",
                                theNamePre,
                                weaponRunicNames[theItem->enchant2]);
                        strcat(buf, buf2);
                        if (theItem->enchant2 == W_SLAYING) {
                            describeMonsterClass(buf3, theItem->vorpalEnemy, false, RU_ACC);
                            if (monsterClassHasAcidicMonster(theItem->vorpalEnemy)) {
                                sprintf(buf2, "Атакуя %s, это оружие не подвергается коррозии и всегда убивает с одного удара. ",
                                        buf3);
                            } else {
                                sprintf(buf2, "Это оружие всегда убивает с одного удара %s. ",
                                        buf3);
                            }
                            strcat(buf, buf2);
                        } else if (theItem->enchant2 == W_MULTIPLICITY) {
                            if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                                const fixpt nextEnchant = enchant + enchantMagnitude() * enchantIncrement(theItem);
                                char images[COLS * 2], images2[COLS * 2];
                                spectralImages(images, theItem, weaponImageCount(enchant));
                                spectralImages(images2, theItem, weaponImageCount(nextEnchant));
                                sprintf(buf2, "С вероятностью %i%% при попадании по врагу %s %s с твоими точностью и силой атаки и через %i %s %s. (Если зачаровать %s, с вероятностью %i%% будут появляться %s на %i %s.)",
                                        runicWeaponChance(theItem, false, 0),
                                        ruPluralWord(weaponImageCount(enchant), "появится", "появятся", "появятся"),
                                        images,
                                        weaponImageDuration(enchant),
                                        turnsWord(weaponImageDuration(enchant)),
                                        ruPluralWord(weaponImageCount(enchant), "исчезнет", "исчезнут", "исчезнут"),
                                        theNameAcc,
                                        runicWeaponChance(theItem, true, nextEnchant),
                                        images2,
                                        weaponImageDuration(nextEnchant),
                                        turnsWord(weaponImageDuration(nextEnchant)));
                            } else {
                                strcpy(buf2, "Иногда при попадании по врагу появляются призрачные копии этого оружия с твоими точностью и силой атаки и вскоре исчезают.");
                            }
                            strcat(buf, buf2);
                        } else {
                            if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                                if (runicWeaponChance(theItem, false, 0) < 2
                                    && rogue.strength - player.weaknessAmount < theItem->strengthRequired) {

                                    strcpy(buf2, "Из-за недостатка силы руны почти никогда не срабатывают, но иногда при");
                                } else {
                                    sprintf(buf2, "С вероятностью %i%% при",
                                            runicWeaponChance(theItem, false, 0));
                                }
                                strcat(buf, buf2);
                            } else {
                                strcat(buf, "Иногда при");
                            }
                            sprintf(buf2, " попадании по врагу %s",
                                    weaponRunicEffectDescriptions[theItem->enchant2]);
                            strcat(buf, buf2);

                            if ((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience) {
                                switch (theItem->enchant2) {
                                    case W_SPEED:
                                        strcat(buf, ". ");
                                        break;
                                    case W_PARALYSIS:
                                        sprintf(buf2, " на %i %s. ",
                                                (int) (weaponParalysisDuration(enchant)),
                                                turnsWord(weaponParalysisDuration(enchant)));
                                        strcat(buf, buf2);
                                        nextLevelState = (int) (weaponParalysisDuration(enchant + enchantMagnitude() * enchantIncrement(theItem)));
                                        break;
                                    case W_SLOWING:
                                        sprintf(buf2, " на %i %s. ",
                                                weaponSlowDuration(enchant),
                                                turnsWord(weaponSlowDuration(enchant)));
                                        strcat(buf, buf2);
                                        nextLevelState = weaponSlowDuration(enchant + enchantMagnitude() * enchantIncrement(theItem));
                                        break;
                                    case W_CONFUSION:
                                        sprintf(buf2, " на %i %s. ",
                                                weaponConfusionDuration(enchant),
                                                turnsWord(weaponConfusionDuration(enchant)));
                                        strcat(buf, buf2);
                                        nextLevelState = weaponConfusionDuration(enchant + enchantMagnitude() * enchantIncrement(theItem));
                                        break;
                                    case W_FORCE:
                                        sprintf(buf2, " назад на расстояние до %i %s. Если враг врежется в препятствие, он (и любой, в кого он врежется) получит урон, зависящий от пролетевшего расстояния. ",
                                                weaponForceDistance(enchant),
                                                spacesGenWord(weaponForceDistance(enchant)));
                                        strcat(buf, buf2);
                                        nextLevelState = weaponForceDistance(enchant + enchantMagnitude() * enchantIncrement(theItem));
                                        break;
                                    case W_MERCY:
                                        strcpy(buf2, " на 50% своего максимального здоровья. ");
                                        strcat(buf, buf2);
                                        break;
                                    default:
                                        strcpy(buf2, ". ");
                                        strcat(buf, buf2);
                                        break;
                                }

                                if (((theItem->flags & ITEM_IDENTIFIED) || rogue.playbackOmniscience)
                                    && runicWeaponChance(theItem, false, 0) < runicWeaponChance(theItem, true, enchant + enchantMagnitude() * enchantIncrement(theItem))){
                                    sprintf(buf2, "(Если зачаровать %s, вероятность вырастет до %i%%",
                                            theNameAcc,
                                            runicWeaponChance(theItem, true, enchant + enchantMagnitude() * enchantIncrement(theItem)));
                                    strcat(buf, buf2);
                                    if (nextLevelState) {
                                        if (theItem->enchant2 == W_FORCE) {
                                            sprintf(buf2, ", а расстояние - до %i.)",
                                                    nextLevelState);
                                        } else {
                                            sprintf(buf2, ", а длительность - до %i %s.)",
                                                    nextLevelState,
                                                    turnsGenWord(nextLevelState));
                                        }
                                    } else {
                                        strcpy(buf2, ".)");
                                    }
                                    strcat(buf, buf2);
                                }
                            } else {
                                strcat(buf, ". ");
                            }
                        }

                    } else if (theItem->flags & ITEM_IDENTIFIED) {
                        sprintf(buf2, "\n\nПо всей длине %s бегут светящиеся руны на неведомом языке. ",
                                theNameGen);
                        strcat(buf, buf2);
                    }
                }

                // equipped? cursed?
                if (theItem->flags & ITEM_EQUIPPED) {
                    sprintf(buf3, ", и из-за проклятия не можешь выпустить %s из рук", pronounAcc);
                    sprintf(buf2, "\n\nТы держишь %s наготове%s. ",
                            theNameAcc,
                            ((theItem->flags & ITEM_CURSED) ? buf3 : ""));
                    strcat(buf, buf2);
                } else if (((theItem->flags & (ITEM_IDENTIFIED | ITEM_MAGIC_DETECTED)) || rogue.playbackOmniscience)
                           && (theItem->flags & ITEM_CURSED)) {
                    sprintf(buf2, "\n\n%sТы чувствуешь, что в %s таится злая магия.%s ",
                            badColorEscape,
                            theNamePre,
                            whiteColorEscape);
                    strcat(buf, buf2);
                }

            } else if (theItem->category & ARMOR) {

                // runic?
                if (theItem->flags & ITEM_RUNIC) {
                    if ((theItem->flags & ITEM_RUNIC_IDENTIFIED) || rogue.playbackOmniscience) {
                        sprintf(buf2, "\n\nНа %s светятся руны %s. ",
                                theNamePre,
                                armorRunicNames[theItem->enchant2]);
                        strcat(buf, buf2);

                        // A_MULTIPLICITY, A_MUTUALITY, A_ABSORPTION, A_REPRISAL, A_IMMUNITY, A_REFLECTION, A_BURDEN, A_VULNERABILITY, A_IMMOLATION
                        switch (theItem->enchant2) {
                            case A_MULTIPLICITY:
                                sprintf(buf2, "Пока ты носишь эту броню, с вероятностью 33%% при попадании вражеской атаки %s %i %s нападающего на 3 хода. ",
                                        ruPluralWord(armorImageCount(enchant), "появится", "появятся", "появятся"),
                                        armorImageCount(enchant),
                                        ruPluralWord(armorImageCount(enchant), "союзный призрачный двойник", "союзных призрачных двойника", "союзных призрачных двойников"));
                                if (armorImageCount(enchant + enchantMagnitude() * enchantIncrement(theItem)) > armorImageCount(enchant)) {
                                    sprintf(buf3, "(Если зачаровать %s, число двойников вырастет до %i.) ",
                                            theNameAcc,
                                            (armorImageCount(enchant + enchantMagnitude() * enchantIncrement(theItem))));
                                    strcat(buf2, buf3);
                                }
                                break;
                            case A_MUTUALITY:
                                strcpy(buf2, "Пока ты носишь эту броню, урон от физических атак будет поровну делиться между тобой и всеми соседними врагами. ");
                                break;
                            case A_ABSORPTION:
                                if (theItem->flags & ITEM_IDENTIFIED) {
                                    sprintf(buf2, "Броня будет снижать урон входящих атак на случайную величину от 1 до %i, то есть до %i%% твоего нынешнего максимума здоровья. (Если зачаровать %s, этот предел %s %i.) ",
                                            (int) armorAbsorptionMax(enchant),
                                            (int) (100 * armorAbsorptionMax(enchant) / player.info.maxHP),
                                            theNameAcc,
                                            (armorAbsorptionMax(enchant) == armorAbsorptionMax(enchant + enchantIncrement(theItem)) ? "останется равен" : "вырастет до"),
                                            (int) armorAbsorptionMax(enchant + enchantMagnitude() * enchantIncrement(theItem)));
                                } else {
                                    strcpy(buf2, "Броня снижает урон входящих атак на случайную величину, которая зависит от уровня зачарования. ");
                                }
                                break;
                            case A_REPRISAL:
                                if (theItem->flags & ITEM_IDENTIFIED) {
                                    sprintf(buf2, "Любой враг, атакующий тебя, сам получит %i%% нанесённого им урона. (Если зачаровать %s, доля вырастет до %i%%.) ",
                                            armorReprisalPercent(enchant),
                                            theNameAcc,
                                            armorReprisalPercent(enchant + enchantMagnitude() * enchantIncrement(theItem)));
                                } else {
                                    strcpy(buf2, "Любой враг, атакующий тебя, сам получит часть нанесённого им урона (она зависит от уровня зачарования). ");
                                }
                                break;
                            case A_IMMUNITY:
                                describeMonsterClass(buf3, theItem->vorpalEnemy, false, RU_GEN);
                                sprintf(buf2, "Броня полностью защищает от атак %s. ",
                                        buf3);
                                break;
                            case A_REFLECTION:
                                if (theItem->flags & ITEM_IDENTIFIED) {
                                    if (theItem->enchant1 > 0) {
                                        short reflectChance = reflectionChance(enchant);
                                        short reflectChance2 = reflectionChance(enchant + enchantMagnitude() * enchantIncrement(theItem));
                                        sprintf(buf2, "Пока ты носишь эту броню, ты будешь отклонять %i%% вражеских заклинаний, причём в %i%% случаев - прямо обратно в заклинателя. (Если зачаровать броню, эти числа вырастут до %i%% и %i%%.) ",
                                                reflectChance,
                                                reflectChance * reflectChance / 100,
                                                reflectChance2,
                                                reflectChance2 * reflectChance2 / 100);
                                    } else if (theItem->enchant1 < 0) {
                                        short reflectChance = reflectionChance(enchant);
                                        short reflectChance2 = reflectionChance(enchant + enchantMagnitude() * enchantIncrement(theItem));
                                        sprintf(buf2, "Пока ты носишь эту броню, %i%% твоих собственных заклинаний будут отклоняться от цели, причём в %i%% случаев - прямо в тебя. (Если зачаровать броню, эти числа снизятся до %i%% и %i%%.) ",
                                                reflectChance,
                                                reflectChance * reflectChance / 100,
                                                reflectChance2,
                                                reflectChance2 * reflectChance2 / 100);
                                    }
                                } else {
                                    strcpy(buf2, "Пока ты носишь эту броню, ты будешь отклонять часть вражеских заклинаний; она зависит от уровня зачарования. ");
                                }
                                break;
                            case A_RESPIRATION:
                                strcpy(buf2, "Пока ты носишь эту броню, вокруг тебя держится облачко свежего воздуха: пар и ядовитые газы тебе не страшны. ");
                                break;
                            case A_DAMPENING:
                                strcpy(buf2, "Пока ты носишь эту броню, она безопасно гасит ударную волну любых взрывов (хотя обжечься всё ещё можно). ");
                                break;
                            case A_BURDEN:
                                strcpy(buf2, "С вероятностью 10% при поглощении удара требование брони к силе навсегда вырастет. ");
                                break;
                            case A_VULNERABILITY:
                                strcpy(buf2, "Пока ты носишь эту броню, входящие атаки наносят вдвое больше урона. ");
                                break;
                            case A_IMMOLATION:
                                strcpy(buf2, "С вероятностью 10% при поглощении удара броня взорвётся пламенем. ");
                                break;
                            default:
                                break;
                        }
                        strcat(buf, buf2);
                    } else if (theItem->flags & ITEM_IDENTIFIED) {
                        sprintf(buf2, "\n\nВокруг %s вьются светящиеся руны на неведомом языке. ",
                                theNameGen);
                        strcat(buf, buf2);
                    }
                }

                // equipped? cursed?
                if (theItem->flags & ITEM_EQUIPPED) {
                    sprintf(buf3, ", и из-за проклятия ты не можешь %s снять", pronounAcc);
                    sprintf(buf2, "\n\nНа тебе %s%s. ",
                            theName,
                            ((theItem->flags & ITEM_CURSED) ? buf3 : ""));
                    strcat(buf, buf2);
                } else if (((theItem->flags & (ITEM_IDENTIFIED | ITEM_MAGIC_DETECTED)) || rogue.playbackOmniscience)
                           && (theItem->flags & ITEM_CURSED)) {
                    sprintf(buf2, "\n\n%sТы чувствуешь, что в %s таится злая магия.%s ",
                            badColorEscape,
                            theNamePre,
                            whiteColorEscape);
                    strcat(buf, buf2);
                }

            }
            break;

        case STAFF:

            // charges
            new = apparentRingBonus(RING_WISDOM);
            if ((theItem->flags & ITEM_IDENTIFIED)  || rogue.playbackOmniscience) {
                const long long rechargeTurns = FP_DIV(staffChargeDuration(theItem), 10 * ringWisdomMultiplier(new * FP_FACTOR));
                sprintf(buf2, "\n\nУ %s %s %i %s из %i; новый заряд накапливается%s примерно за %lli %s. ",
                        theNameGen,
                        ruPluralWord(theItem->charges, "остался", "осталось", "осталось"),
                        theItem->charges,
                        chargesWord(theItem->charges),
                        theItem->enchant1,
                        new == 0 ? "" : " (с твоими нынешними кольцами)",
                        rechargeTurns,
                        turnsWord(rechargeTurns));
                strcat(buf, buf2);
            } else if (theItem->flags & ITEM_MAX_CHARGES_KNOWN) {
                const long long rechargeTurns = FP_DIV(staffChargeDuration(theItem), 10 * ringWisdomMultiplier(new * FP_FACTOR));
                sprintf(buf2, "\n\nУ %s не больше %i %s; новый заряд накапливается%s примерно за %lli %s. ",
                        theNameGen,
                        theItem->enchant1,
                        ruPluralWord(theItem->enchant1, "заряда", "зарядов", "зарядов"),
                        new == 0 ? "" : " (с твоими нынешними кольцами)",
                        rechargeTurns,
                        turnsWord(rechargeTurns));
                strcat(buf, buf2);
            } else {
                strcat(buf, " ");
            }

            if (theItem->lastUsed[0] > 0 && theItem->lastUsed[1] > 0 && theItem->lastUsed[2] > 0) {
                sprintf(buf2, "В последний раз ты пользовался им %li, %li и %li %s назад. ",
                        rogue.absoluteTurnNumber - theItem->lastUsed[0],
                        rogue.absoluteTurnNumber - theItem->lastUsed[1],
                        rogue.absoluteTurnNumber - theItem->lastUsed[2],
                        turnsWord(rogue.absoluteTurnNumber - theItem->lastUsed[2]));
                strcat(buf, buf2);
            } else if (theItem->lastUsed[0] > 0 && theItem->lastUsed[1] > 0) {
                sprintf(buf2, "В последний раз ты пользовался им %li и %li %s назад. ",
                        rogue.absoluteTurnNumber - theItem->lastUsed[0],
                        rogue.absoluteTurnNumber - theItem->lastUsed[1],
                        turnsWord(rogue.absoluteTurnNumber - theItem->lastUsed[1]));
                strcat(buf, buf2);
            } else if (theItem->lastUsed[0] > 0) {
                turnsSinceLatestUse = rogue.absoluteTurnNumber - theItem->lastUsed[0];
                sprintf(buf2, "В последний раз ты пользовался им %li %s назад. ",
                        turnsSinceLatestUse,
                        turnsWord(turnsSinceLatestUse));
                strcat(buf, buf2);
            }

            // effect description
            if (((theItem->flags & (ITEM_IDENTIFIED | ITEM_MAX_CHARGES_KNOWN)) && staffTable[theItem->kind].identified)
                || rogue.playbackOmniscience) {
                const fixpt nextEnchant = enchant + enchantMagnitude() * FP_FACTOR;
                switch (theItem->kind) {
                    case STAFF_LIGHTNING:
                        sprintf(buf2, "Этот посох наносит урон каждому существу на линии огня; защиты от него нет. (Если зачаровать посох, средний урон вырастет на %i%%.)",
                                (int) (100 * (staffDamageLow(nextEnchant) + staffDamageHigh(nextEnchant)) / (staffDamageLow(enchant) + staffDamageHigh(enchant)) - 100));
                        break;
                    case STAFF_FIRE:
                        sprintf(buf2, "Этот посох наносит урон любому существу, в которое попадёт, если только оно не защищено от огня. (Если зачаровать посох, средний урон вырастет на %i%%.) Кроме того, он поджигает существ и горючую местность.",
                                (int) (100 * (staffDamageLow(nextEnchant) + staffDamageHigh(nextEnchant)) / (staffDamageLow(enchant) + staffDamageHigh(enchant)) - 100));
                        break;
                    case STAFF_POISON:
                        sprintf(buf2, "Заряд этого посоха отравит любое существо, в которое попадёт, на %i %s. (Если зачаровать посох, срок вырастет до %i %s.)",
                                staffPoison(enchant),
                                turnsWord(staffPoison(enchant)),
                                staffPoison(nextEnchant),
                                turnsGenWord(staffPoison(nextEnchant)));
                        break;
                    case STAFF_TUNNELING:
                        sprintf(buf2, "Заряд этого посоха растворит %i %s преград. (Если зачаровать посох, слоёв станет %i.)",
                                theItem->enchant1,
                                ruPluralWord(theItem->enchant1, "слой", "слоя", "слоёв"),
                                theItem->enchant1 + enchantMagnitude());
                        break;
                    case STAFF_BLINKING:
                        sprintf(buf2, "Этот посох позволяет переместиться на расстояние до %i %s. (Если зачаровать посох, дальность вырастет до %i.)",
                                staffBlinkDistance(enchant),
                                spacesGenWord(staffBlinkDistance(enchant)),
                                staffBlinkDistance(nextEnchant));
                        break;
                    case STAFF_ENTRANCEMENT:
                        sprintf(buf2, "Этот посох заставит цель повторять твои движения в течение %i %s. (Если зачаровать посох, срок вырастет до %i %s.)",
                                staffEntrancementDuration(enchant),
                                turnsGenWord(staffEntrancementDuration(enchant)),
                                staffEntrancementDuration(nextEnchant),
                                turnsGenWord(staffEntrancementDuration(nextEnchant)));
                        break;
                    case STAFF_HEALING:
                        if (enchant / FP_FACTOR < 10) {
                            sprintf(buf2, "Этот посох восстановит цели %i%% её максимального здоровья. (Если зачаровать посох, - %i%%.)",
                                    theItem->enchant1 * 10,
                                    (theItem->enchant1 + enchantMagnitude()) * 10);
                        } else {
                            strcpy(buf2, "Этот посох полностью исцелит цель.");
                        }
                        break;
                    case STAFF_HASTE:
                        sprintf(buf2, "Этот посох вдвое ускорит цель на %i %s. (Если зачаровать посох, срок вырастет до %i %s.)",
                                staffHasteDuration(enchant),
                                turnsWord(staffHasteDuration(enchant)),
                                staffHasteDuration(nextEnchant),
                                turnsGenWord(staffHasteDuration(nextEnchant)));
                        break;
                    case STAFF_OBSTRUCTION:
                        strcpy(buf2, "");
                        break;
                    case STAFF_DISCORD:
                        sprintf(buf2, "Этот посох посеет раздор на %i %s. (Если зачаровать посох, срок вырастет до %i %s.)",
                                staffDiscordDuration(enchant),
                                turnsWord(staffDiscordDuration(enchant)),
                                staffDiscordDuration(nextEnchant),
                                turnsGenWord(staffDiscordDuration(nextEnchant)));
                        break;
                    case STAFF_CONJURATION:
                        sprintf(buf2, "Посох призовёт на службу %i %s. (Если зачаровать посох, клинков станет %i.)",
                                staffBladeCount(enchant),
                                ruPluralWord(staffBladeCount(enchant), "призрачный клинок", "призрачных клинка", "призрачных клинков"),
                                staffBladeCount(nextEnchant));
                        break;
                    case STAFF_PROTECTION:
                        sprintf(buf2, "Этот посох на срок до 20 ходов защитит существо от урона до %i. (Если зачаровать посох, предел вырастет до %i.)",
                                staffProtection(enchant) / 10,
                                staffProtection(nextEnchant) / 10);
                        break;
                    default:
                        strcpy(buf2, "Никто не знает, что делает этот посох.");
                        break;
                }
                if (buf2[0]) {
                    strcat(buf, "\n\n");
                    strcat(buf, buf2);
                }
            }
            break;

        case WAND: {
            const int addedCharges = wandTable[theItem->kind].range.lowerBound * enchantMagnitude();
            strcat(buf, "\n\n");
            if ((theItem->flags & (ITEM_IDENTIFIED | ITEM_MAX_CHARGES_KNOWN)) || rogue.playbackOmniscience) {
                if (theItem->charges) {
                    sprintf(buf2, "%s %i %s. Зачарование добавит этому жезлу %i %s.",
                            ruPluralWord(theItem->charges, "Остался", "Осталось", "Осталось"),
                            theItem->charges,
                            chargesWord(theItem->charges),
                            addedCharges,
                            chargesWord(addedCharges));
                } else {
                    sprintf(buf2, "Зарядов не осталось. Зачарование добавит этому жезлу %i %s.",
                            addedCharges,
                            chargesWord(addedCharges));
                }
            } else {
                if (theItem->enchant2) {
                    sprintf(buf2, "Ты использовал этот жезл %i %s, но не знаешь, сколько зарядов осталось и остались ли они вообще.",
                            theItem->enchant2,
                            ruPluralWord(theItem->enchant2, "раз", "раза", "раз"));
                } else {
                    strcpy(buf2, "Ты ещё не пользовался этим жезлом.");
                }

                if (wandTable[theItem->kind].identified) {
                    strcat(buf, buf2);
                    sprintf(buf2, " Жезлы этого вида встречаются с %i-%i зарядами. Зачарование добавит этому жезлу %i %s.",
                            wandTable[theItem->kind].range.lowerBound,
                            wandTable[theItem->kind].range.upperBound,
                            addedCharges,
                            chargesWord(addedCharges));
                }
            }
            strcat(buf, buf2);
            break;
        }

        case RING:
            if (((theItem->flags & ITEM_IDENTIFIED) && ringTable[theItem->kind].identified) || rogue.playbackOmniscience) {
                if (theItem->enchant1) {
                    switch (theItem->kind) {
                        case RING_CLAIRVOYANCE:
                            if (theItem->enchant1 > 0) {
                                sprintf(buf2, "\n\nЭто кольцо даёт магическое зрение в радиусе %i. (Если зачаровать кольцо, радиус вырастет до %i.)",
                                        theItem->enchant1 + 1,
                                        theItem->enchant1 + 1 + enchantMagnitude());
                            } else {
                                sprintf(buf2, "\n\nЭто кольцо магически ослепляет тебя в радиусе %i. (Если зачаровать кольцо, радиус уменьшится до %i.)",
                                        (theItem->enchant1 * -1) + 1,
                                        (theItem->enchant1 * -1) + 1 - enchantMagnitude());
                            }
                            strcat(buf, buf2);
                            break;
                        case RING_REGENERATION: {
                            const long regenTurns = (long) (turnsForFullRegenInThousandths(enchant) / 1000);
                            const long regenTurns2 = (long) (turnsForFullRegenInThousandths(enchant + enchantMagnitude() * FP_FACTOR) / 1000);
                            sprintf(buf2, "\n\nС этим кольцом ты полностью восстановишь здоровье за %li %s (а не за %li). (Если зачаровать кольцо, срок сократится до %li %s.)",
                                    regenTurns,
                                    turnsWord(regenTurns),
                                    (long) TURNS_FOR_FULL_REGEN,
                                    regenTurns2,
                                    turnsGenWord(regenTurns2));
                            strcat(buf, buf2);
                            break;
                        }
                        case RING_TRANSFERENCE:
                            sprintf(buf2, "\n\nПрямой урон, нанесённый существу (в ближнем бою или иначе), будет %s тебя на %i%% от нанесённого урона. (Если зачаровать кольцо, это значение %s до %i%%.)",
                                    (theItem->enchant1 >= 0 ? "исцелять" : "ранить"),
                                    abs(theItem->enchant1) * 5,
                                    (theItem->enchant1 >= 0 ? "вырастет" : "уменьшится"),
                                    abs(theItem->enchant1 + enchantMagnitude()) * 5);
                            strcat(buf, buf2);
                            break;
                        case RING_WISDOM:
                            sprintf(buf2, "\n\nПока ты носишь это кольцо, твои посохи перезаряжаются со скоростью %i%% от обычной. (Если зачаровать кольцо, скорость вырастет до %i%% от обычной.)",
                                    (int) (100 * ringWisdomMultiplier(enchant) / FP_FACTOR),
                                    (int) (100 * ringWisdomMultiplier(enchant + enchantMagnitude() * FP_FACTOR) / FP_FACTOR));
                            strcat(buf, buf2);
                            break;
                        case RING_REAPING:
                            sprintf(buf2, "\n\nКаждый удар оружием будет %s твои посохи и обереги на 0-%i %s за каждую единицу нанесённого урона. (Если зачаровать кольцо, это значение %s до 0-%i %s за единицу урона.)",
                                    (theItem->enchant1 >= 0 ? "перезаряжать" : "разряжать"),
                                    abs(theItem->enchant1),
                                    turnsWord(abs(theItem->enchant1)),
                                    (theItem->enchant1 >= 0 ? "вырастет" : "уменьшится"),
                                    abs(theItem->enchant1 + enchantMagnitude()),
                                    turnsGenWord(abs(theItem->enchant1 + enchantMagnitude())));
                            strcat(buf, buf2);
                            break;
                        default:
                            break;
                    }
                }
            } else {
                sprintf(buf2, "\n\nСвойства кольца откроются, если проносить его %s%i %s",
                        (theItem->charges == gameConst->ringDelayToAutoID ? "" : "ещё "),
                        theItem->charges,
                        turnsWord(theItem->charges));
                strcat(buf, buf2);

                if (!(theItem->flags & ITEM_IDENTIFIED) && (theItem->charges < gameConst->ringDelayToAutoID || (theItem->flags & ITEM_MAGIC_DETECTED))) {
                    sprintf(buf2, ", а до тех пор оно будет действовать в лучшем случае как кольцо +%i.", theItem->timesEnchanted + 1);
                    strcat(buf, buf2);
                } else {
                    strcat(buf, ".");
                }
            }

            // equipped? cursed?
            if (theItem->flags & ITEM_EQUIPPED) {
                sprintf(buf2, "\n\n%s у тебя на пальце%s. ",
                        capName,
                        ((theItem->flags & ITEM_CURSED) ? ", и из-за проклятия ты не можешь его снять" : ""));
                strcat(buf, buf2);
            } else if (((theItem->flags & (ITEM_IDENTIFIED | ITEM_MAGIC_DETECTED)) || rogue.playbackOmniscience)
                       && (theItem->flags & ITEM_CURSED)) {
                sprintf(buf2, "\n\n%sТы чувствуешь, что в %s таится злая магия.%s ",
                        badColorEscape,
                        theNamePre,
                        whiteColorEscape);
                strcat(buf, buf2);
            }
            break;
        case CHARM: {
            const int recharge = charmRechargeDelay(theItem->kind, theItem->enchant1);
            const int recharge2 = charmRechargeDelay(theItem->kind, theItem->enchant1 + enchantMagnitude());
            const int duration = charmEffectDuration(theItem->kind, theItem->enchant1);
            const int duration2 = charmEffectDuration(theItem->kind, theItem->enchant1 + enchantMagnitude());
            const fixpt nextEnchant = enchant + enchantMagnitude() * FP_FACTOR;
            switch (theItem->kind) {
                case CHARM_HEALTH:
                    sprintf(buf2, "\n\nПри использовании оберег восстановит %i%% твоего здоровья и перезарядится за %i %s. (Если зачаровать оберег, он будет восстанавливать %i%% здоровья и перезаряжаться за %i %s.)",
                            charmHealing(enchant),
                            recharge, turnsWord(recharge),
                            charmHealing(nextEnchant),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_PROTECTION:
                    sprintf(buf2, "\n\nПри использовании оберег на срок до 20 ходов защитит тебя от урона в размере до %i%% твоего полного здоровья и перезарядится за %i %s. (Если зачаровать оберег, защита составит до %i%% полного здоровья, а перезарядка - %i %s.)",
                            100 * charmProtection(enchant) / 10 / player.info.maxHP,
                            recharge, turnsWord(recharge),
                            100 * charmProtection(nextEnchant) / 10 / player.info.maxHP,
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_HASTE:
                    sprintf(buf2, "\n\nПри использовании оберег ускорит тебя на %i %s и перезарядится за %i %s. (Если зачаровать оберег, ускорение продлится %i %s, а перезарядка займёт %i %s.)",
                            duration, turnsWord(duration),
                            recharge, turnsWord(recharge),
                            duration2, turnsWord(duration2),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_FIRE_IMMUNITY:
                    sprintf(buf2, "\n\nПри использовании оберег защитит тебя от огня на %i %s и перезарядится за %i %s. (Если зачаровать оберег, защита продлится %i %s, а перезарядка займёт %i %s.)",
                            duration, turnsWord(duration),
                            recharge, turnsWord(recharge),
                            duration2, turnsWord(duration2),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_INVISIBILITY:
                    sprintf(buf2, "\n\nПри использовании оберег сделает тебя невидимым на %i %s и перезарядится за %i %s. Пока ты невидим, монстры дальше двух клеток не могут тебя выследить. (Если зачаровать оберег, невидимость продлится %i %s, а перезарядка займёт %i %s.)",
                            duration, turnsWord(duration),
                            recharge, turnsWord(recharge),
                            duration2, turnsWord(duration2),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_TELEPATHY:
                    sprintf(buf2, "\n\nПри использовании оберег даст тебе телепатию на %i %s и перезарядится за %i %s. (Если зачаровать оберег, телепатия продлится %i %s, а перезарядка займёт %i %s.)",
                            duration, turnsWord(duration),
                            recharge, turnsWord(recharge),
                            duration2, turnsWord(duration2),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_LEVITATION:
                    sprintf(buf2, "\n\nПри использовании оберег поднимет тебя в воздух на %i %s и перезарядится за %i %s. (Если зачаровать оберег, левитация продлится %i %s, а перезарядка займёт %i %s.)",
                            duration, turnsWord(duration),
                            recharge, turnsWord(recharge),
                            duration2, turnsWord(duration2),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_SHATTERING:
                    sprintf(buf2, "\n\nПри использовании оберег растворит ближние стены на расстоянии до %i %s и перезарядится за %i %s. (Если зачаровать оберег, дальность составит до %i %s, а перезарядка - %i %s.)",
                            charmShattering(enchant), spacesGenWord(charmShattering(enchant)),
                            recharge, turnsWord(recharge),
                            charmShattering(nextEnchant), spacesGenWord(charmShattering(nextEnchant)),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_GUARDIAN:
                    sprintf(buf2, "\n\nПри использовании появится страж на %i %s, а оберег перезарядится за %i %s. (Если зачаровать оберег, страж продержится %i %s, а перезарядка займёт %i %s.)",
                            charmGuardianLifespan(enchant), turnsWord(charmGuardianLifespan(enchant)),
                            recharge, turnsWord(recharge),
                            charmGuardianLifespan(nextEnchant), turnsWord(charmGuardianLifespan(nextEnchant)),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_TELEPORTATION:
                    sprintf(buf2, "\n\nПри использовании оберег перенесёт тебя в другое место подземелья и перезарядится за %i %s. (Если зачаровать оберег, перезарядка займёт %i %s.)",
                            recharge, turnsWord(recharge),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_RECHARGING:
                    sprintf(buf2, "\n\nПри использовании оберег перезарядит твои посохи (но не жезлы и не обереги), а сам перезарядится за %i %s. (Если зачаровать оберег, перезарядка займёт %i %s.)",
                            recharge, turnsWord(recharge),
                            recharge2, turnsWord(recharge2));
                    break;
                case CHARM_NEGATION:
                    // +1 to match the radius used by negationBlast() in useCharm().
                    sprintf(buf2, "\n\nПри использовании оберег испустит волну антимагии на расстояние до %i %s и снимет все магические эффекты с тебя, а также с существ и лежащих предметов в поле зрения. Перезарядка займёт %i %s. (Если зачаровать оберег, волна достанет до %i %s, а перезарядка займёт %i %s.)",
                            charmNegationRadius(enchant) + 1, spacesGenWord(charmNegationRadius(enchant) + 1),
                            recharge, turnsWord(recharge),
                            charmNegationRadius(nextEnchant) + 1, spacesGenWord(charmNegationRadius(nextEnchant) + 1),
                            recharge2, turnsWord(recharge2));
                    break;
                default:
                    break;
            }
            strcat(buf, buf2);
            break;
        }
        default:
            break;
    }
}

static boolean displayMagicCharForItem(item *theItem) {
    if (!(theItem->flags & ITEM_MAGIC_DETECTED)
        || (theItem->category & PRENAMED_CATEGORY)) {
        return false;
    } else {
        return true;
    }
}

char displayInventory(unsigned short categoryMask,
                      unsigned long requiredFlags,
                      unsigned long forbiddenFlags,
                      boolean waitForAcknowledge,
                      boolean includeButtons) {
    item *theItem;
    short i, j, m, maxLength = 0, itemNumber, itemCount, equippedItemCount;
    short extraLineCount = 0;
    item *itemList[DROWS];
    char buf[COLS*3];
    char theKey;
    rogueEvent theEvent;
    boolean magicDetected, repeatDisplay;
    short highlightItemLine, itemSpaceRemaining;
    brogueButton buttons[50] = {{{0}}};
    short actionKey = -1;
    color darkItemColor;

    char whiteColorEscapeSequence[20],
    grayColorEscapeSequence[20],
    yellowColorEscapeSequence[20],
    darkYellowColorEscapeSequence[20],
    goodColorEscapeSequence[20],
    badColorEscapeSequence[20];
    char *magicEscapePtr;

    assureCosmeticRNG;

    clearCursorPath();


    screenDisplayBuffer dbuf;
    clearDisplayBuffer(&dbuf);

    whiteColorEscapeSequence[0] = '\0';
    encodeMessageColor(whiteColorEscapeSequence, 0, &white);
    grayColorEscapeSequence[0] = '\0';
    encodeMessageColor(grayColorEscapeSequence, 0, &gray);
    yellowColorEscapeSequence[0] = '\0';
    encodeMessageColor(yellowColorEscapeSequence, 0, &itemColor);
    darkItemColor = itemColor;
    applyColorAverage(&darkItemColor, &black, 50);
    darkYellowColorEscapeSequence[0] = '\0';
    encodeMessageColor(darkYellowColorEscapeSequence, 0, &darkItemColor);
    goodColorEscapeSequence[0] = '\0';
    encodeMessageColor(goodColorEscapeSequence, 0, &goodMessageColor);
    badColorEscapeSequence[0] = '\0';
    encodeMessageColor(badColorEscapeSequence, 0, &badMessageColor);

    if (packItems->nextItem == NULL) {
        confirmMessages();
        message("Твой рюкзак пуст!", 0);
        restoreRNG;
        return 0;
    }

    magicDetected = false;
    for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        if (displayMagicCharForItem(theItem) && (theItem->flags & ITEM_MAGIC_DETECTED)) {
            magicDetected = true;
        }
    }

    // List the items in the order we want to display them, with equipped items at the top.
    itemNumber = 0;
    equippedItemCount = 0;
    // First, the equipped weapon if any.
    if (rogue.weapon) {
        itemList[itemNumber] = rogue.weapon;
        itemNumber++;
        equippedItemCount++;
    }
    // Now, the equipped armor if any.
    if (rogue.armor) {
        itemList[itemNumber] = rogue.armor;
        itemNumber++;
        equippedItemCount++;
    }
    // Now, the equipped rings, if any.
    if (rogue.ringLeft) {
        itemList[itemNumber] = rogue.ringLeft;
        itemNumber++;
        equippedItemCount++;
    }
    if (rogue.ringRight) {
        itemList[itemNumber] = rogue.ringRight;
        itemNumber++;
        equippedItemCount++;
    }
    // Now all of the non-equipped items.
    for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        if (!(theItem->flags & ITEM_EQUIPPED)) {
            itemList[itemNumber] = theItem;
            itemNumber++;
        }
    }

    // Initialize the buttons:
    for (i=0; i < max(MAX_PACK_ITEMS, ROWS); i++) {
        buttons[i].y = mapToWindowY(i + (equippedItemCount && i >= equippedItemCount ? 1 : 0));
        buttons[i].buttonColor = black;
        buttons[i].opacity = INTERFACE_OPACITY;
        buttons[i].flags |= B_DRAW;
    }
    // Now prepare the buttons.
    const char closeParen = KEYBOARD_LABELS ? ')' : ' ';
    for (i=0; i<itemNumber; i++) {
        theItem = itemList[i];
        // Set button parameters for the item:
        buttons[i].flags |= (B_DRAW | B_GRADIENT | B_ENABLED);
        if (!waitForAcknowledge) {
            buttons[i].flags |= B_KEYPRESS_HIGHLIGHT;
        }
        buttons[i].hotkey[0] = theItem->inventoryLetter;
        buttons[i].hotkey[1] = theItem->inventoryLetter + 'A' - 'a';

        if ((theItem->category & categoryMask) &&
            !(~(theItem->flags) & requiredFlags) &&
            !(theItem->flags & forbiddenFlags)) {

            buttons[i].flags |= (B_HOVER_ENABLED);
        }

        // Set the text for the button:
        itemName(theItem, buf, true, true, (buttons[i].flags & B_HOVER_ENABLED) ? &white : &gray);
        upperCase(buf);

        if ((theItem->flags & ITEM_MAGIC_DETECTED)
            && !(theItem->category & AMULET)) { // Won't include food, keys, lumenstones or amulet.

            int polarity = itemMagicPolarity(theItem);
            if (polarity == 0) {
                buttons[i].symbol[0] = '-';
                magicEscapePtr = yellowColorEscapeSequence;
            } else if (polarity == 1) {
                buttons[i].symbol[0] = G_GOOD_MAGIC;
                magicEscapePtr = goodColorEscapeSequence;
            } else {
                buttons[i].symbol[0] = G_BAD_MAGIC;
                magicEscapePtr = badColorEscapeSequence;
            }

            // The first '*' is the magic detection symbol, e.g. '-' for non-magical.
            // The second '*' is the item character, e.g. ':' for food.
            sprintf(buttons[i].text, " %c%c %s* %s* %s%s%s%s",
                    KEYBOARD_LABELS ? theItem->inventoryLetter : ' ',
                    (theItem->flags & ITEM_PROTECTED ? '}' : closeParen),
                    magicEscapePtr,
                    (buttons[i].flags & B_HOVER_ENABLED) ? yellowColorEscapeSequence : darkYellowColorEscapeSequence,
                    (buttons[i].flags & B_HOVER_ENABLED) ? whiteColorEscapeSequence : grayColorEscapeSequence,
                    buf,
                    grayColorEscapeSequence,
                    (theItem->flags & ITEM_EQUIPPED ? ((theItem->category & WEAPON) ? " (в руке) " : " (надето) ") : ""));
            buttons[i].symbol[1] = theItem->displayChar;
        } else {
            sprintf(buttons[i].text, " %c%c %s%s* %s%s%s%s", // The '*' is the item character, e.g. ':' for food.
                    KEYBOARD_LABELS ? theItem->inventoryLetter : ' ',
                    (theItem->flags & ITEM_PROTECTED ? '}' : closeParen),
                    (magicDetected ? "  " : ""), // For proper spacing when this item is not detected but another is.
                    (buttons[i].flags & B_HOVER_ENABLED) ? yellowColorEscapeSequence : darkYellowColorEscapeSequence,
                    (buttons[i].flags & B_HOVER_ENABLED) ? whiteColorEscapeSequence : grayColorEscapeSequence,
                    buf,
                    grayColorEscapeSequence,
                    (theItem->flags & ITEM_EQUIPPED ? ((theItem->category & WEAPON) ? " (в руке) " : " (надето) ") : ""));
            buttons[i].symbol[0] = theItem->displayChar;
        }

        // Keep track of the maximum width needed:
        maxLength = max(maxLength, strLenWithoutEscapes(buttons[i].text));

        //      itemList[itemNumber] = theItem;
        //
        //      itemNumber++;
    }
    //printf("\nMaxlength: %i", maxLength);
    itemCount = itemNumber;
    if (!itemNumber) {
        confirmMessages();
        message("Таких предметов нет!", 0);
        restoreRNG;
        return 0;
    }
    if (waitForAcknowledge) {
        // Add the two extra lines as disabled buttons.
        itemSpaceRemaining = MAX_PACK_ITEMS - numberOfItemsInPack();
        if (itemSpaceRemaining) {
            sprintf(buttons[itemNumber + extraLineCount].text, "%s%s    Места ещё для %i %s.",
                    grayColorEscapeSequence,
                    (magicDetected ? "  " : ""),
                    itemSpaceRemaining,
                    ruPluralWord(itemSpaceRemaining, "предмета", "предметов", "предметов"));
        } else {
            sprintf(buttons[itemNumber + extraLineCount].text, "%s%s    Рюкзак полон.",
                    grayColorEscapeSequence,
                    (magicDetected ? "  " : ""));
        }
        maxLength = max(maxLength, (strLenWithoutEscapes(buttons[itemNumber + extraLineCount].text)));
        extraLineCount++;

        sprintf(buttons[itemNumber + extraLineCount].text,
                KEYBOARD_LABELS ? "%s%s -- нажми (a-z), чтобы узнать больше -- " : "%s%s -- коснись предмета, чтобы узнать больше -- ",
                grayColorEscapeSequence,
                (magicDetected ? "  " : ""));
        maxLength = max(maxLength, (strLenWithoutEscapes(buttons[itemNumber + extraLineCount].text)));
        extraLineCount++;
    }
    if (equippedItemCount) {
        // Add a separator button to fill in the blank line between equipped and unequipped items.
        sprintf(buttons[itemNumber + extraLineCount].text, "      %s%s---",
                (magicDetected ? "  " : ""),
                grayColorEscapeSequence);
        buttons[itemNumber + extraLineCount].y = mapToWindowY(equippedItemCount);
        extraLineCount++;
    }

    for (i=0; i < itemNumber + extraLineCount; i++) {

        // Position the button.
        buttons[i].x = COLS - maxLength;

        // Pad the button label with space, so the button reaches to the right edge of the screen.
        m = strlen(buttons[i].text);
        for (j=buttons[i].x + strLenWithoutEscapes(buttons[i].text); j < COLS; j++) {
            buttons[i].text[m] = ' ';
            m++;
        }
        buttons[i].text[m] = '\0';

        // Display the button. This would be redundant with the button loop,
        // except that we want the display to stick around until we get rid of it.
        drawButton(&(buttons[i]), BUTTON_NORMAL, &dbuf);
    }

    // Add invisible previous and next buttons, so up and down arrows can select items.
    // Previous
    buttons[itemNumber + extraLineCount + 0].flags = B_ENABLED; // clear everything else
    buttons[itemNumber + extraLineCount + 0].hotkey[0] = NUMPAD_8;
    buttons[itemNumber + extraLineCount + 0].hotkey[1] = UP_ARROW;
    // Next
    buttons[itemNumber + extraLineCount + 1].flags = B_ENABLED; // clear everything else
    buttons[itemNumber + extraLineCount + 1].hotkey[0] = NUMPAD_2;
    buttons[itemNumber + extraLineCount + 1].hotkey[1] = DOWN_ARROW;

    const SavedDisplayBuffer rbuf = saveDisplayBuffer();
    overlayDisplayBuffer(&dbuf);

    do {
        repeatDisplay = false;

        // Do the button loop.
        highlightItemLine = -1;
        restoreDisplayBuffer(&rbuf);   // Remove the inventory display while the buttons are active,
                                            // since they look the same and we don't want their opacities to stack.

        highlightItemLine = buttonInputLoop(buttons,
                                            itemCount + extraLineCount + 2, // the 2 is for up/down hotkeys
                                            COLS - maxLength,
                                            mapToWindowY(0),
                                            maxLength,
                                            itemNumber + extraLineCount,
                                            &theEvent);
        if (highlightItemLine == itemNumber + extraLineCount + 0) {
            // Up key
            highlightItemLine = itemNumber - 1;
            theEvent.shiftKey = true;
        } else if (highlightItemLine == itemNumber + extraLineCount + 1) {
            // Down key
            highlightItemLine = 0;
            theEvent.shiftKey = true;
        }

        if (highlightItemLine >= 0) {
            theKey = itemList[highlightItemLine]->inventoryLetter;
            theItem = itemList[highlightItemLine];
        } else {
            theKey = ESCAPE_KEY;
        }

        // Was an item selected?
        if (highlightItemLine > -1 && (waitForAcknowledge || theEvent.shiftKey || theEvent.controlKey)) {

            do {
                // Yes. Highlight the selected item. Do this by changing the button color and re-displaying it.

                overlayDisplayBuffer(&dbuf);

                //buttons[highlightItemLine].buttonColor = interfaceBoxColor;
                drawButton(&(buttons[highlightItemLine]), BUTTON_PRESSED, NULL);
                //buttons[highlightItemLine].buttonColor = black;

                if (theEvent.shiftKey || theEvent.controlKey || waitForAcknowledge) {
                    // Display an information window about the item.
                    actionKey = printCarriedItemDetails(theItem, max(2, mapToWindowX(DCOLS - maxLength - 42)), mapToWindowY(2), 40, includeButtons);

                    restoreDisplayBuffer(&rbuf); // remove the item info window

                    if (actionKey == -1) {
                        repeatDisplay = true;
                        overlayDisplayBuffer(&dbuf); // redisplay the inventory
                    } else {
                        restoreRNG;
                        repeatDisplay = false;
                        restoreDisplayBuffer(&rbuf); // restore the original screen
                    }

                    switch (actionKey) {
                        case APPLY_KEY:
                            apply(theItem);
                            break;
                        case EQUIP_KEY:
                            equip(theItem);
                            break;
                        case UNEQUIP_KEY:
                            unequip(theItem);
                            break;
                        case DROP_KEY:
                            drop(theItem);
                            break;
                        case THROW_KEY:
                            throwCommand(theItem, false);
                            break;
                        case RELABEL_KEY:
                            relabel(theItem);
                            break;
                        case CALL_KEY:
                            call(theItem);
                            break;
                        case UP_KEY:
                            highlightItemLine = highlightItemLine - 1;
                            if (highlightItemLine < 0) {
                                highlightItemLine = itemNumber - 1;
                            }
                            break;
                        case DOWN_KEY:
                            highlightItemLine = highlightItemLine + 1;
                            if (highlightItemLine >= itemNumber) {
                                highlightItemLine = 0;
                            }
                            break;
                        default:
                            break;
                    }

                    if (actionKey == UP_KEY || actionKey == DOWN_KEY) {
                        theKey = itemList[highlightItemLine]->inventoryLetter;
                        theItem = itemList[highlightItemLine];
                    } else if (actionKey > -1) {
                        // Player took an action directly from the item screen; we're done here.
                        restoreRNG;
                        return 0;
                    }
                }
            } while (actionKey == UP_KEY || actionKey == DOWN_KEY);
        }
    } while (repeatDisplay); // so you can get info on multiple items sequentially

    restoreDisplayBuffer(&rbuf); // restore the original screen

    restoreRNG;
    return theKey;
}

short numberOfMatchingPackItems(unsigned short categoryMask,
                                unsigned long requiredFlags, unsigned long forbiddenFlags,
                                boolean displayErrors) {
    item *theItem;
    short matchingItemCount = 0;

    if (packItems->nextItem == NULL) {
        if (displayErrors) {
            confirmMessages();
            message("Твой рюкзак пуст!", 0);
        }
        return 0;
    }

    for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {

        if (theItem->category & categoryMask &&
            !(~(theItem->flags) & requiredFlags) &&
            !(theItem->flags & forbiddenFlags)) {

            matchingItemCount++;
        }
    }

    if (matchingItemCount == 0) {
        if (displayErrors) {
            confirmMessages();
            message("У тебя нет ничего подходящего.", 0);
        }
        return 0;
    }

    return matchingItemCount;
}

void updateEncumbrance(void) {
    short moveSpeed, attackSpeed;

    moveSpeed = player.info.movementSpeed;
    attackSpeed = player.info.attackSpeed;

    if (player.status[STATUS_HASTED]) {
        moveSpeed /= 2;
        attackSpeed /= 2;
    } else if (player.status[STATUS_SLOWED]) {
        moveSpeed *= 2;
        attackSpeed *= 2;
    }

    player.movementSpeed = moveSpeed;
    player.attackSpeed = attackSpeed;

    recalculateEquipmentBonuses();
}

// Estimates the armor value of the given item, assuming the item is unenchanted.
float armorValueIfUnenchanted(const item *theItem) {
    float averageValue = (armorTable[theItem->kind].range.upperBound + armorTable[theItem->kind].range.lowerBound) / 2;
    float strengthAdjusted = averageValue + 10 * strengthModifier(theItem) / FP_FACTOR;
    return max(0, strengthAdjusted / 10);
}

// Calculates the armor value to display to the player (estimated if the item is unidentified).
float displayedArmorValue(void) {
    if (!rogue.armor || (rogue.armor->flags & ITEM_IDENTIFIED)) {
        return ((float) player.info.defense) / 10;
    } else {
        return armorValueIfUnenchanted(rogue.armor);
    }
}

void strengthCheck(const item *theItem, boolean noisy) {
    char buf1[COLS], buf2[COLS*2];
    short strengthDeficiency;

    updateEncumbrance();
    if (noisy && theItem) {
        if (theItem->category & WEAPON && theItem->strengthRequired > rogue.strength - player.weaknessAmount) {
            strengthDeficiency = theItem->strengthRequired - max(0, rogue.strength - player.weaknessAmount);
            strcpy(buf1, "");
            itemNameCase(theItem, buf1, false, false, NULL, RU_ACC);
            sprintf(buf2, "Ты с трудом поднимаешь %s: не хватает силы (%i).", buf1, strengthDeficiency);
            message(buf2, 0);
        }

        if (theItem->category & ARMOR && theItem->strengthRequired > rogue.strength - player.weaknessAmount) {
            strengthDeficiency = theItem->strengthRequired - max(0, rogue.strength - player.weaknessAmount);
            strcpy(buf1, "");
            itemNameCase(theItem, buf1, false, false, NULL, RU_GEN);
            sprintf(buf2, "Ты шатаешься под тяжестью %s: не хватает силы (%i).",
                    buf1, strengthDeficiency);
            message(buf2, 0);
        }
    }
}

// Will prompt for an item if none is given.
// Equips the item and records input if successful.
// Player's failure to select an item will result in failure.
// Failure does not record input.
void equip(item *theItem) {
    unsigned char command[10];
    short c = 0;
    item *theItem2;

    command[c++] = EQUIP_KEY;
    if (!theItem) {
        theItem = promptForItemOfType((WEAPON|ARMOR|RING), 0, ITEM_EQUIPPED,
                                      KEYBOARD_LABELS ? "Надеть что? (a-z, shift - подробнее; <esc> - отмена)" : "Надеть что?", true);
    }
    if (theItem == NULL) {
        return;
    }

    theItem2 = NULL;
    command[c++] = theItem->inventoryLetter;

    if (theItem->category & (WEAPON|ARMOR|RING)) {

        if (theItem->category & RING) {
            if (theItem->flags & ITEM_EQUIPPED) {
                confirmMessages();
                message("это кольцо уже надето.", 0);
                return;
            } else if (rogue.ringLeft && rogue.ringRight) {
                confirmMessages();
                theItem2 = promptForItemOfType((RING), ITEM_EQUIPPED, 0,
                                               "На тебе уже два кольца; какое снять?", true);
                if (!theItem2 || theItem2->category != RING || !(theItem2->flags & ITEM_EQUIPPED)) {
                    if (theItem2) { // No message if canceled or did an inventory action instead.
                        message("Неверный выбор.", 0);
                    }
                    return;
                } else {
                    command[c++] = theItem2->inventoryLetter;
                }
            }
        }

        if (theItem->flags & ITEM_EQUIPPED) {
            confirmMessages();
            message("это уже надето.", 0);
            return;
        }

        if (theItem->category & (WEAPON | ARMOR)) {
            // Swapped out rings are handled above
            theItem2 = theItem->category & WEAPON ? rogue.weapon : rogue.armor;
        }

        if (!equipItem(theItem, false, theItem2)) {
            return; // equip failed because current item is cursed
        }

        command[c] = '\0';
        recordKeystrokeSequence(command);

        // Something is only swapped in if something else swapped out
        rogue.swappedOut = theItem2;
        rogue.swappedIn = rogue.swappedOut ? theItem : NULL;

        playerTurnEnded();
    } else {
        confirmMessages();
        message("Это нельзя надеть.", 0);
    }
}

// Returns whether the given item is a key that can unlock the given location.
// An item qualifies if:
// (1) it's a key (has ITEM_IS_KEY flag),
// (2) its originDepth matches the depth, and
// (3) either its key (x, y) location matches (x, y), or its machine number matches the machine number at (x, y).
static boolean keyMatchesLocation(item *theItem, pos loc) {
    if ((theItem->flags & ITEM_IS_KEY)
        && theItem->originDepth == rogue.depthLevel) {

        for (int i=0; i < KEY_ID_MAXIMUM && (theItem->keyLoc[i].loc.x || theItem->keyLoc[i].machine); i++) {
            if (posEq(theItem->keyLoc[i].loc, loc)) {
                return true;
            } else if (theItem->keyLoc[i].machine == pmapAt(loc)->machineNumber) {
                return true;
            }
        }
    }
    return false;
}

item *keyInPackFor(pos loc) {
    item *theItem;

    for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        if (keyMatchesLocation(theItem, loc)) {
            return theItem;
        }
    }
    return NULL;
}

item *keyOnTileAt(pos loc) {
    item *theItem;
    creature *monst;

    if ((pmapAt(loc)->flags & HAS_PLAYER) && posEq(player.loc, loc) && keyInPackFor(loc)) {

        return keyInPackFor(loc);
    }
    if (pmapAt(loc)->flags & HAS_ITEM) {
        theItem = itemAtLoc(loc);
        if (keyMatchesLocation(theItem, loc)) {
            return theItem;
        }
    }
    if (pmapAt(loc)->flags & HAS_MONSTER) {
        monst = monsterAtLoc(loc);
        if (monst->carriedItem) {
            theItem = monst->carriedItem;
            if (keyMatchesLocation(theItem, loc)) {
                return theItem;
            }
        }
    }
    return NULL;
}

// Aggroes out to the given distance.
void aggravateMonsters(short distance, short x, short y, const color *flashColor) {
    short i, j, **grid;

    rogue.wpCoordinates[0] = (pos) { x, y };
    refreshWaypoint(0);

    grid = allocGrid();
    fillGrid(grid, 0);
    calculateDistances(grid, x, y, T_PATHING_BLOCKER, NULL, true, false);

    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (grid[monst->loc.x][monst->loc.y] <= distance) {
            if (monst->creatureState == MONSTER_SLEEPING) {
                wakeUp(monst);
            }
            if (monst->creatureState != MONSTER_ALLY && monst->leader != &player) {
                alertMonster(monst);
                monst->info.flags &= ~MONST_MAINTAINS_DISTANCE;
                monst->info.abilityFlags &= ~MA_AVOID_CORRIDORS;
            }
        }
    }
    for (i=0; i<DCOLS; i++) {
        for (j=0; j<DROWS; j++) {
            if (grid[i][j] >= 0 && grid[i][j] <= distance) {
                scentMap[i][j] = 0;
                addScentToCell(i, j, 2 * grid[i][j]);
            }
        }
    }

    if (player.loc.x == x && player.loc.y == y) {
        player.status[STATUS_AGGRAVATING] = player.maxStatus[STATUS_AGGRAVATING] = distance;
        rogue.stealthRange = currentStealthRange();
    }

    if (grid[player.loc.x][player.loc.y] >= 0 && grid[player.loc.x][player.loc.y] <= distance) {
        discover(x, y);
        discoverCell(x, y);
        colorFlash(flashColor, 0, (DISCOVERED | MAGIC_MAPPED), 10, distance, x, y);
        if (!playerCanSee(x, y)) {
            message("Ты слышишь пронзительный визг: кто-то поблизости задел сигнальную ловушку.", 0);
        }
    }

    freeGrid(grid);
}

// Generates a list of coordinates extending in a straight line
// from originLoc (not included in the output), through targetLoc,
// all the way to the edge of the map.
// Any straight line passing through the target cell generates a valid
// path; the function tries several lines and picks the one that works
// best for the specified bolt type.
// The list is terminated by a marker (-1, -1).
// Returns the number of entries in the list (not counting the terminal marker).
short getLineCoordinates(pos listOfCoordinates[], const pos originLoc, const pos targetLoc, const bolt *theBolt) {
    fixpt point[2], step[2];
    short listLength;
    int score, bestScore = 0, offset, bestOffset = 0;

    // Set of candidate waypoints strategically placed within a diamond shape.
    // For why they must be within a diamond, google "diamond-exit rule".
    const int numOffsets = 21;
    const fixpt offsets[][2] = {
        {50, 50}, // center of the square first (coordinates are in %)
        {40, 40}, {60, 40}, {60, 60}, {40, 60},
        {50, 30}, {70, 50}, {50, 70}, {30, 50},
        {50, 20}, {80, 50}, {50, 80}, {20, 50},
        {50, 10}, {90, 50}, {50, 90}, {10, 50},
        {50,  1}, {99, 50}, {50, 99}, { 1, 50} };

    if (originLoc.x == targetLoc.x && originLoc.y == targetLoc.y) {
        listOfCoordinates[0] = INVALID_POS;
        return 0;
    }

    // try all offsets; the last iteration will use the best offset found
    for (offset = 0; offset < numOffsets + 1; offset++) {

        listLength = 0;


            // always shoot from the center of the origin cell
            point[0] = originLoc.x * FP_FACTOR + FP_FACTOR/2;
            point[1] = originLoc.y * FP_FACTOR + FP_FACTOR/2;
            // vector to target
            step[0] = targetLoc.x * FP_FACTOR + offsets[offset < numOffsets ? offset : bestOffset][0] * FP_FACTOR / 100 - point[0];
            step[1] = targetLoc.y * FP_FACTOR + offsets[offset < numOffsets ? offset : bestOffset][1] * FP_FACTOR / 100 - point[1];

        // normalize the step, to move exactly one row or column at a time
        fixpt m = max(llabs(step[0]), llabs(step[1]));
        step[0] = step[0] * FP_FACTOR / m;
        step[1] = step[1] * FP_FACTOR / m;

        // move until we exit the map
        while (true) {
            point[0] += step[0];
            point[1] += step[1];
            listOfCoordinates[listLength] = (pos){
                .x = (point[0] < 0 ? -1 : point[0] / FP_FACTOR),
                .y = (point[1] < 0 ? -1 : point[1] / FP_FACTOR)
            };
            if (!isPosInMap(listOfCoordinates[listLength])) break;
            listLength++;
        };

        // last iteration does not need evaluation, we are returning it anyway
        if (offset == numOffsets) break;

        // No bolt means we don't want any tuning. Returning first path (using center of target)
        if (theBolt == NULL) break;

        // evaluate this path; we will return the path with the highest score
        score = 0;

        boolean passesThroughUnknown = false;
        for (int i = 0; i < listLength; i++) {
            short x = listOfCoordinates[i].x;
            short y = listOfCoordinates[i].y;

            boolean isImpassable = cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_PASSABILITY);
            boolean isOpaque = cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_VISION);
            boolean targetsEnemies = theBolt->flags & BF_TARGET_ENEMIES;
            boolean targetsAllies = theBolt->flags & BF_TARGET_ALLIES;
            boolean burningThrough = (theBolt->flags & BF_FIERY) && cellHasTerrainFlag((pos){ x, y }, T_IS_FLAMMABLE);
            boolean isCastByPlayer = (originLoc.x == player.loc.x && originLoc.y == player.loc.y);

            creature *caster = monsterAtLoc(originLoc);
            creature *monst = monsterAtLoc((pos){ x, y });
            boolean isMonster = monst
                && !(monst->bookkeepingFlags & MB_SUBMERGED)
                && !monsterIsHidden(monst, caster);
            boolean isEnemyOfCaster = (monst && caster && monstersAreEnemies(monst, caster));
            boolean isAllyOfCaster = (monst && caster && monstersAreTeammates(monst, caster));

            // small bonus for making it this far
            score += 2;

            // target reached?
            if (x == targetLoc.x && y == targetLoc.y) {

                if ((!targetsEnemies && !targetsAllies) ||
                    (targetsEnemies && isMonster && isEnemyOfCaster) ||
                    (targetsAllies && isMonster && isAllyOfCaster)) {

                    // Big bonus for hitting the target, but that bonus
                    // is lower if this path uses an unknown tile.
                    score += passesThroughUnknown ? 2500 : 5000;
                }

                break; // we don't care about anything beyond the target--if the player did, they would have selected a farther target
            }

            // if the caster is the player, undiscovered cells don't count (lest we reveal something about them)
            if (isCastByPlayer && !(pmap[x][y].flags & (DISCOVERED | MAGIC_MAPPED))) {
                // Remember that this path used an unknown cell, so that a
                // less-risky path can be used instead if one is known.
                passesThroughUnknown = true;
                continue;
            }

            // nothing can get through impregnable obstacles
            if (isImpassable && pmap[x][y].flags & IMPREGNABLE) {
                break;
            }

            // tunneling goes through everything
            if (theBolt->boltEffect == BE_TUNNELING) {
                score += (isImpassable ? 50 : isOpaque ? 10 : 0);
                continue;
            }

            // hitting a creature with a bolt meant for enemies
            if (isMonster && targetsEnemies) {
                score += isEnemyOfCaster ? 50 : -200;
            }

            // hitting a creature with a bolt meant for allies
            if (isMonster && targetsAllies) {
                score += isAllyOfCaster ? 50 : -200;
            }

            // small penalty for setting terrain on fire (to prefer not to)
            if (burningThrough) {
                score -= 1;
            }

            // check for obstruction
            if (isMonster && (theBolt->flags & BF_PASSES_THRU_CREATURES)) continue;
            if (isMonster || isImpassable || (isOpaque && !burningThrough)) break;
        }

        if (score > bestScore) {
            bestScore = score;
            bestOffset = offset;
        }
    }

    // demarcate the end of the list
    listOfCoordinates[listLength] = INVALID_POS;

    return listLength;
}

// If a hypothetical bolt were launched from originLoc toward targetLoc,
// with a given max distance and a toggle as to whether it halts at its impact location
// or one space prior, where would it stop?
// Takes into account the caster's knowledge; i.e. won't be blocked by monsters
// that the caster is not aware of.
void getImpactLoc(pos *returnLoc, const pos originLoc, const pos targetLoc,
                  const short maxDistance, const boolean returnLastEmptySpace, const bolt *theBolt) {
    pos coords[DCOLS + 1];
    short i, n;
    creature *monst;

    n = getLineCoordinates(coords, originLoc, targetLoc, theBolt);
    n = min(n, maxDistance);
    for (i=0; i<n; i++) {
        monst = monsterAtLoc(coords[i]);
        if (monst
            && !monsterIsHidden(monst, monsterAtLoc(originLoc))
            && !(monst->bookkeepingFlags & MB_SUBMERGED)) {
            // Imaginary bolt hit the player or a monster.
            break;
        }
        if (cellHasTerrainFlag(coords[i], (T_OBSTRUCTS_VISION | T_OBSTRUCTS_PASSABILITY))) {
            break;
        }
    }
    if (i == maxDistance) {
        *returnLoc = coords[i-1];
    } else if (returnLastEmptySpace) {
        if (i == 0) {
            *returnLoc = originLoc;
        } else {
            *returnLoc = coords[i-1];
        }
    } else {
        *returnLoc = coords[i];
    }
    brogueAssert(coordinatesAreInMap(returnLoc->x, returnLoc->y));
}

// Returns true if the two coordinates are unobstructed and diagonally adjacent,
// but their two common neighbors are obstructed and at least one blocks diagonal movement.
static boolean impermissibleKinkBetween(short x1, short y1, short x2, short y2) {
    brogueAssert(coordinatesAreInMap(x1, y1));
    brogueAssert(coordinatesAreInMap(x2, y2));
    if (cellHasTerrainFlag((pos){ x1, y1 }, T_OBSTRUCTS_PASSABILITY)
        || cellHasTerrainFlag((pos){ x2, y2 }, T_OBSTRUCTS_PASSABILITY)) {
        // One of the two locations is obstructed.
        return false;
    }
    if (abs(x1 - x2) != 1
        || abs(y1 - y2) != 1) {
        // Not diagonally adjacent.
        return false;
    }
    if (!cellHasTerrainFlag((pos){ x2, y1 }, T_OBSTRUCTS_PASSABILITY)
        || !cellHasTerrainFlag((pos){ x1, y2 }, T_OBSTRUCTS_PASSABILITY)) {
        // At least one of the common neighbors isn't obstructed.
        return false;
    }
    if (!cellHasTerrainFlag((pos){ x2, y1 }, T_OBSTRUCTS_DIAGONAL_MOVEMENT)
        && !cellHasTerrainFlag((pos){ x1, y2 }, T_OBSTRUCTS_DIAGONAL_MOVEMENT)) {
        // Neither of the common neighbors obstructs diagonal movement.
        return false;
    }
    return true;
}

static boolean tunnelize(short x, short y) {
    enum dungeonLayers layer;
    boolean didSomething = false;
    creature *monst;
    short x2, y2;
    enum directions dir;

    if (pmap[x][y].flags & IMPREGNABLE) {
        return false;
    }
    freeCaptivesEmbeddedAt(x, y);
    if (x == 0 || x == DCOLS - 1 || y == 0 || y == DROWS - 1) {
        pmap[x][y].layers[DUNGEON] = CRYSTAL_WALL; // don't dissolve the boundary walls
        didSomething = true;
    } else {
        for (layer = 0; layer < NUMBER_TERRAIN_LAYERS; layer++) {
            if (tileCatalog[pmap[x][y].layers[layer]].flags & (T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION)) {
                pmap[x][y].layers[layer] = (layer == DUNGEON ? FLOOR : NOTHING);
                didSomething = true;
            }
        }
    }
    if (didSomething) {
        spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_TUNNELIZE], true, false);
        if (pmap[x][y].flags & HAS_MONSTER) {
            // Kill turrets and sentinels if you tunnelize them.
            monst = monsterAtLoc((pos){ x, y });
            if (monst->info.flags & MONST_ATTACKABLE_THRU_WALLS) {
                inflictLethalDamage(NULL, monst);
                killCreature(monst, false);
            }
        }
    }
    if (!cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_DIAGONAL_MOVEMENT)
        && didSomething) {
        // Tunnel out any diagonal kinks between walls.
        for (dir = 0; dir < DIRECTION_COUNT; dir++) {
            x2 = x + nbDirs[dir][0];
            y2 = y + nbDirs[dir][1];
            if (coordinatesAreInMap(x2, y2)
                && impermissibleKinkBetween(x, y, x2, y2)) {

                if ((pmap[x][y2].flags & IMPREGNABLE)
                    || (!(pmap[x2][y].flags & IMPREGNABLE) && rand_percent(50))) {

                    tunnelize(x2, y);
                } else {
                    tunnelize(x, y2);
                }
            }
        }
    }
    return didSomething;
}

/// @brief Checks if a monster will be affected by a negation bolt or blast
/// @param monst The monster
/// @param isBolt True to check for a negation bolt. False for negation blast.
/// @return True if negation will have an effect
static boolean negationWillAffectMonster(const creature *monst, boolean isBolt) {

    // negation bolts don't affect monsters that always reflect. negation never affects the warden.
    if ((isBolt && (monst->info.abilityFlags & MA_REFLECT_100))
        || (monst->info.flags & MONST_INVULNERABLE)) {
        return false;
    }

    if ((monst->info.abilityFlags & ~MA_NON_NEGATABLE_ABILITIES)
        || (monst->bookkeepingFlags & MB_SEIZING)
        || (monst->info.flags & MONST_DIES_IF_NEGATED)
        || (monst->info.flags & NEGATABLE_TRAITS)
        || (monst->info.flags & MONST_IMMUNE_TO_FIRE)
        || ((monst->info.flags & MONST_FIERY) && (monst->status[STATUS_BURNING]))
        || (monst->status[STATUS_IMMUNE_TO_FIRE])
        || (monst->status[STATUS_SLOWED])
        || (monst->status[STATUS_HASTED])
        || (monst->status[STATUS_CONFUSED])
        || (monst->status[STATUS_ENTRANCED])
        || (monst->status[STATUS_DISCORDANT])
        || (monst->status[STATUS_SHIELDED])
        || (monst->status[STATUS_INVISIBLE])
        || (monst->status[STATUS_LEVITATING])
        || (monst->movementSpeed != monst->info.movementSpeed)
        || (monst->attackSpeed != monst->info.attackSpeed)
        || (monst->mutationIndex > -1 && mutationCatalog[monst->mutationIndex].canBeNegated)) {
        return true;
    }

    // any negatable bolts?
    for (int i = 0; i < 20; i++) {
        if (monst->info.bolts[i] && !(boltCatalog[monst->info.bolts[i]].flags & BF_NOT_NEGATABLE)) {
            return true;
        }
    }

    return false;
}

/* Negates the given creature. Returns true if there was an effect for the purpose of identifying a wand of negation.
 * If the creature was stripped of any traits or abilities, the wasNegated property is set, which is used for display in
 * sidebar and the creature's description.
 */
boolean negate(creature *monst) {
    short i, j;
    enum boltType backupBolts[20];
    char buf[DCOLS * 3], monstName[DCOLS];
    boolean negated = false;

    monsterName(monstName, monst, true, RU_NOM);

    if (monst->info.abilityFlags & ~MA_NON_NEGATABLE_ABILITIES) {
        monst->info.abilityFlags &= MA_NON_NEGATABLE_ABILITIES; // negated monsters lose all special abilities
        negated = true;
        monst->wasNegated = true;
    }

    if (monst->bookkeepingFlags & MB_SEIZING){
        monst->bookkeepingFlags &= ~MB_SEIZING;
        negated = true;
    }

    if (monst->info.flags & MONST_DIES_IF_NEGATED) {
        if (monst->status[STATUS_LEVITATING]) {
            sprintf(buf, "%s растворяется в воздухе", monstName);
        } else if (monst->info.flags & MONST_INANIMATE) {
            sprintf(buf, "%s разлетается на мелкие осколки", monstName);
        } else {
            sprintf(buf, "%s безжизненно падает наземь", monstName);
        }
        killCreature(monst, false);
        combatMessage(buf, messageColorFromVictim(monst));
        negated = true;
    } else if (!(monst->info.flags & MONST_INVULNERABLE)) {
        if (canNegateCreatureStatusEffects(monst)) {
            negated = true;
            negateCreatureStatusEffects(monst);
        }
        if (monst->info.flags & MONST_IMMUNE_TO_FIRE) {
            monst->info.flags &= ~MONST_IMMUNE_TO_FIRE;
            monst->wasNegated = true;
            negated = true;
        }
        if (monst->movementSpeed != monst->info.movementSpeed) {
            monst->movementSpeed = monst->info.movementSpeed;
            negated = true;
        }
        if (monst->attackSpeed != monst->info.attackSpeed) {
            monst->attackSpeed = monst->info.attackSpeed;
            negated = true;
        }

        if (monst != &player && monst->mutationIndex > -1 && mutationCatalog[monst->mutationIndex].canBeNegated) {

            monst->mutationIndex = -1;
            negated = true;
            monst->wasNegated = true;
        }
        if (monst != &player && (monst->info.flags & NEGATABLE_TRAITS)) {
            if ((monst->info.flags & MONST_FIERY) && monst->status[STATUS_BURNING]) {
                extinguishFireOnCreature(monst);
            }
            monst->info.flags &= ~NEGATABLE_TRAITS;
            negated = true;
            monst->wasNegated = true;
            refreshDungeonCell(monst->loc);
            refreshSideBar(-1, -1, false);
        }
        for (i = 0; i < 20; i++) {
            backupBolts[i] = monst->info.bolts[i];
            if (monst->info.bolts[i] && !(boltCatalog[monst->info.bolts[i]].flags & BF_NOT_NEGATABLE)) {
                monst->info.bolts[i] = BOLT_NONE;
                negated = true;
                monst->wasNegated = true;
            }
        }
        for (i = 0, j = 0; i < 20 && backupBolts[i]; i++) {
            if (boltCatalog[backupBolts[i]].flags & BF_NOT_NEGATABLE) {
                monst->info.bolts[j] = backupBolts[i];
                j++;
            }
        }
        monst->newPowerCount = monst->totalPowerCount; // Allies can re-learn lost ability slots.
        applyInstantTileEffectsToCreature(monst); // in case it should immediately die or fall into a chasm
    }

    if (negated && monst != &player && !(monst->info.flags & MONST_DIES_IF_NEGATED)) {
        sprintf(buf, "%s лишается своих особых свойств", monstName);
        resolvePronounEscapes(buf, monst);
        combatMessage(buf, messageColorFromVictim(monst));
    }

    return negated;
}

// Adds one to the creature's weakness, sets the weakness status duration to maxDuration.
void weaken(creature *monst, short maxDuration) {
    if (monst->weaknessAmount < 10) {
        monst->weaknessAmount++;
    }
    monst->status[STATUS_WEAKENED] = max(monst->status[STATUS_WEAKENED], maxDuration);
    monst->maxStatus[STATUS_WEAKENED] = max(monst->maxStatus[STATUS_WEAKENED], maxDuration);
    if (monst == &player) {
        messageWithColor("твои мышцы слабеют: по жилам разливается изнуряющий яд.", &badMessageColor, 0);
        strengthCheck(rogue.weapon, true);
        strengthCheck(rogue.armor, true);
    }
}

// True if the creature polymorphed; false if not.
static boolean polymorph(creature *monst) {
    short previousDamageTaken, healthFraction, newMonsterIndex;

    if (monst == &player || (monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
        return false; // Sorry, this is not Nethack.
    }

    if (monst->creatureState == MONSTER_FLEEING
        && (monst->info.flags & (MONST_MAINTAINS_DISTANCE | MONST_FLEES_NEAR_DEATH)) || (monst->info.abilityFlags & MA_HIT_STEAL_FLEE)) {

        monst->creatureState = MONSTER_TRACKING_SCENT;
        monst->creatureMode = MODE_NORMAL;
    }

    unAlly(monst); // Sorry, no cheap dragon allies.
    monst->mutationIndex = -1; // Polymorph cures mutation -- basic science.

    // After polymorphing, don't "drop" any creature on death (e.g. phylactery, phoenix egg)
    if (monst->carriedMonster) {
        freeCreature(monst->carriedMonster);
        monst->carriedMonster = NULL;
    }

    healthFraction = monst->currentHP * 1000 / monst->info.maxHP;
    previousDamageTaken = monst->info.maxHP - monst->currentHP;

    do {
        newMonsterIndex = rand_range(1, NUMBER_MONSTER_KINDS - 1);
    } while (monsterCatalog[newMonsterIndex].flags & (MONST_INANIMATE | MONST_NO_POLYMORPH) // Can't turn something into an inanimate object or lich/phoenix/warden.
             || newMonsterIndex == monst->info.monsterID); // Can't stay the same monster.
    monst->info = monsterCatalog[newMonsterIndex]; // Presto change-o!

    monst->currentHP = max(1, max(healthFraction * monst->info.maxHP / 1000, monst->info.maxHP - previousDamageTaken));

    monst->movementSpeed = monst->info.movementSpeed;
    monst->attackSpeed = monst->info.attackSpeed;
    if (monst->status[STATUS_HASTED]) {
        monst->movementSpeed /= 2;
        monst->attackSpeed /= 2;
    }
    if (monst->status[STATUS_SLOWED]) {
        monst->movementSpeed *= 2;
        monst->attackSpeed *= 2;
    }
    monst->wasNegated = false;
    initializeStatus(monst);

    if (monst->bookkeepingFlags & (MB_LEADER | MB_CAPTIVE)) {
        demoteMonsterFromLeadership(monst);
        if (monst->bookkeepingFlags & MB_CAPTIVE) {
            monst->bookkeepingFlags &= ~MB_CAPTIVE;
            monst->creatureState = MONSTER_TRACKING_SCENT;
        }
    }
    // A leader can also be a follower (a pack conjurer leading its summoned
    // blades), so detach it from its own leader as well.
    if (monst->bookkeepingFlags & MB_FOLLOWER) {
        creature *formerLeader = monst->leader;
        monst->bookkeepingFlags &= ~MB_FOLLOWER;
        monst->leader = NULL;
        if (formerLeader && formerLeader != monst) {
            checkForContinuedLeadership(formerLeader);
        }
    }
    monst->bookkeepingFlags &= ~(MB_SEIZING | MB_SEIZED);

    monst->ticksUntilTurn = max(monst->ticksUntilTurn, 101);

    refreshDungeonCell(monst->loc);
    if (boltCatalog[BOLT_POLYMORPH].backColor) {
        flashMonster(monst, boltCatalog[BOLT_POLYMORPH].backColor, 100);
    }
    return true;
}

void slow(creature *monst, short turns) {
    if (!(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
        monst->status[STATUS_SLOWED] = monst->maxStatus[STATUS_SLOWED] = turns;
        monst->status[STATUS_HASTED] = 0;
        if (monst == &player) {
            updateEncumbrance();
            message("ты чувствуешь, что замедляешься.", 0);
        } else {
            monst->movementSpeed = monst->info.movementSpeed * 2;
            monst->attackSpeed = monst->info.attackSpeed * 2;
        }
    }
}

void haste(creature *monst, short turns) {
    if (monst && !(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
        monst->status[STATUS_SLOWED] = 0;
        monst->status[STATUS_HASTED] = monst->maxStatus[STATUS_HASTED] = turns;
        if (monst == &player) {
            updateEncumbrance();
            message("ты чувствуешь, что ускоряешься.", 0);
        } else {
            monst->movementSpeed = monst->info.movementSpeed / 2;
            monst->attackSpeed = monst->info.attackSpeed / 2;
        }
    }
}

void heal(creature *monst, short percent, boolean panacea) {
    char buf[COLS], monstName[COLS];
    boolean wasAtFullHealth = (monst->currentHP >= monst->info.maxHP);
    monst->currentHP = min(monst->info.maxHP, monst->currentHP + percent * monst->info.maxHP / 100);
    if (panacea) {
        if (monst->status[STATUS_HALLUCINATING] > 1) {
            monst->status[STATUS_HALLUCINATING] = 1;
        }
        if (monst->status[STATUS_CONFUSED] > 1) {
            monst->status[STATUS_CONFUSED] = 1;
        }
        if (monst->status[STATUS_NAUSEOUS] > 1) {
            monst->status[STATUS_NAUSEOUS] = 1;
        }
        if (monst->status[STATUS_SLOWED] > 1) {
            monst->status[STATUS_SLOWED] = 1;
        }
        if (monst->status[STATUS_WEAKENED] > 1) {
            monst->weaknessAmount = 0;
            monst->status[STATUS_WEAKENED] = 0;
            updateEncumbrance();
        }
        if (monst->status[STATUS_POISONED]) {
            monst->poisonAmount = 0;
            monst->status[STATUS_POISONED] = 0;
        }
        if (monst->status[STATUS_DARKNESS] > 0) {
            monst->status[STATUS_DARKNESS] = 0;
            if (monst == &player) {
                updateMinersLightRadius();
                updateVision(true);
            }
        }
    }
    if (canDirectlySeeMonster(monst)
        && monst != &player
        && !panacea
        && !wasAtFullHealth) {

        monsterName(monstName, monst, true, RU_NOM);
        sprintf(buf, "%s выглядит здоровее", monstName);
        combatMessage(buf, NULL);
    }
}

static void makePlayerTelepathic(short duration) {
    player.status[STATUS_TELEPATHIC] = player.maxStatus[STATUS_TELEPATHIC] = duration;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        refreshDungeonCell(monst->loc);
    }
    if (!hasNextCreature(iterateCreatures(monsters))) {
        message("каким-то образом ты понимаешь, что сейчас ты один на этой глубине.", 0);
    } else {
        message("каким-то образом ты чувствуешь присутствие чужих разумов!", 0);
    }
}

static void rechargeItems(unsigned long categories) {
    item *tempItem;
    short x, y, z, i, categoryCount;
    char buf[DCOLS * 3];

    x = y = z = 0; // x counts staffs, y counts wands, z counts charms
    for (tempItem = packItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
        if (tempItem->category & categories & STAFF) {
            x++;
            tempItem->charges = tempItem->enchant1;
            tempItem->enchant2 = (tempItem->kind == STAFF_BLINKING || tempItem->kind == STAFF_OBSTRUCTION ? 10000 : 5000) / tempItem->enchant1;
        }
        if (tempItem->category & categories & WAND) {
            y++;
            tempItem->charges++;
        }
        if (tempItem->category & categories & CHARM) {
            z++;
            tempItem->charges = 0;
        }
    }

    categoryCount = (x ? 1 : 0) + (y ? 1 : 0) + (z ? 1 : 0);

    if (categoryCount) {
        i = 0;
        strcpy(buf, x + y + z == 1 ? "по рюкзаку прокатывается волна энергии: заряжен " : "по рюкзаку прокатывается волна энергии: заряжены ");
        if (x) {
            i++;
            strcat(buf, x == 1 ? "посох" : "посохи");
            if (i == categoryCount - 1) {
                strcat(buf, " и ");
            } else if (i <= categoryCount - 2) {
                strcat(buf, ", ");
            }
        }
        if (y) {
            i++;
            strcat(buf, y == 1 ? "жезл" : "жезлы");
            if (i == categoryCount - 1) {
                strcat(buf, " и ");
            } else if (i <= categoryCount - 2) {
                strcat(buf, ", ");
            }
        }
        if (z) {
            strcat(buf, z == 1 ? "оберег" : "обереги");
        }
        strcat(buf, ".");
        message(buf, 0);
    } else {
        message("по рюкзаку прокатывается волна энергии, но ничего не происходит.", 0);
    }
}

static void negationBlast(const char *emitterName, const short distance) {
    item *theItem;
    char buf[DCOLS];

    sprintf(buf, "%s испускает оцепеняющий поток антимагии!", emitterName);
    messageWithColor(buf, &itemMessageColor, 0);
    colorFlash(&pink, 0, IN_FIELD_OF_VIEW, 3 + distance / 5, distance, player.loc.x, player.loc.y);
    negate(&player);
    flashMonster(&player, &pink, 100);
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if ((pmapAt(monst->loc)->flags & IN_FIELD_OF_VIEW)
            && withinBlastRadius(player.loc, monst->loc, distance)) {

            if (canSeeMonster(monst)) {
                flashMonster(monst, &pink, 100);
            }
            negate(monst); // This can be fatal.
        }
    }
    for (theItem = floorItems; theItem != NULL; theItem = theItem->nextItem) {
        if ((pmapAt(theItem->loc)->flags & IN_FIELD_OF_VIEW)
            && withinBlastRadius(player.loc, theItem->loc, distance)) {

            theItem->flags &= ~(ITEM_MAGIC_DETECTED | ITEM_CURSED);
            switch (theItem->category) {
                case WEAPON:
                case ARMOR:
                    theItem->enchant1 = theItem->enchant2 = theItem->charges = 0;
                    theItem->flags &= ~(ITEM_RUNIC | ITEM_RUNIC_HINTED | ITEM_RUNIC_IDENTIFIED | ITEM_PROTECTED);
                    identify(theItem);
                    pmapAt(theItem->loc)->flags &= ~ITEM_DETECTED;
                    refreshDungeonCell(theItem->loc);
                    break;
                case STAFF:
                    theItem->charges = 0;
                    break;
                case WAND:
                    theItem->charges = 0;
                    theItem->flags |= ITEM_MAX_CHARGES_KNOWN;
                    break;
                case RING:
                    theItem->enchant1 = 0;
                    theItem->flags |= ITEM_IDENTIFIED; // Reveal that it is (now) +0, but not necessarily which kind of ring it is.
                    updateIdentifiableItems();
                    break;
                case CHARM:
                    theItem->charges = charmRechargeDelay(theItem->kind, theItem->enchant1);
                    break;
                default:
                    break;
            }
        }
    }
}

static void discordBlast(const char *emitterName, const short distance) {
    char buf[DCOLS];

    sprintf(buf, "%s испускает волну тревожного пурпурного излучения!", emitterName);
    messageWithColor(buf, &itemMessageColor, 0);
    colorFlash(&discordColor, 0, IN_FIELD_OF_VIEW, 3 + distance / 5, distance, player.loc.x, player.loc.y);
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if ((pmapAt(monst->loc)->flags & IN_FIELD_OF_VIEW)
            && withinBlastRadius(player.loc, monst->loc, distance)) {

            if (!(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                if (canSeeMonster(monst)) {
                    flashMonster(monst, &discordColor, 100);
                }
                monst->status[STATUS_DISCORDANT] = monst->maxStatus[STATUS_DISCORDANT] = 30;
            }
        }
    }
}

static void crystalize(short radius) {
    extern color forceFieldColor;
    short i, j;
    creature *monst;

    for (i=0; i<DCOLS; i++) {
        for (j=0; j < DROWS; j++) {
            if (withinBlastRadius(player.loc, (pos){ i, j }, radius)
                && !(pmap[i][j].flags & IMPREGNABLE)) {

                if (tileCatalog[pmap[i][j].layers[DUNGEON]].flags & (T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION)) {

                    pmap[i][j].layers[DUNGEON] = FORCEFIELD;
                    spawnDungeonFeature(i, j, &dungeonFeatureCatalog[DF_SHATTERING_SPELL], true, false);

                    if (pmap[i][j].flags & HAS_MONSTER) {
                        monst = monsterAtLoc((pos){ i, j });
                        if (monst->info.flags & MONST_ATTACKABLE_THRU_WALLS) {
                            inflictLethalDamage(NULL, monst);
                            killCreature(monst, false);
                        } else {
                            freeCaptivesEmbeddedAt(i, j);
                        }
                    }
                    if (i == 0 || i == DCOLS - 1 || j == 0 || j == DROWS - 1) {
                        pmap[i][j].layers[DUNGEON] = CRYSTAL_WALL; // boundary walls turn to crystal
                    }
                }
            }
        }
    }
    updateVision(false);
    colorFlash(&forceFieldColor, 0, 0, radius, radius, player.loc.x, player.loc.y);
    displayLevel();
    refreshSideBar(-1, -1, false);
}

static boolean imbueInvisibility(creature *monst, short duration) {
    boolean autoID = false;

    if (monst && !(monst->info.flags & (MONST_INANIMATE | MONST_INVISIBLE | MONST_INVULNERABLE))) {
        if (monst == &player || monst->creatureState == MONSTER_ALLY) {
            autoID = true;
        } else if (canSeeMonster(monst) && monsterRevealed(monst)) {
            autoID = true;
        }
        monst->status[STATUS_INVISIBLE] = monst->maxStatus[STATUS_INVISIBLE] = duration;
        refreshDungeonCell(monst->loc);
        refreshSideBar(-1, -1, false);
        if (boltCatalog[BOLT_POLYMORPH].backColor) {
            flashMonster(monst, boltCatalog[BOLT_INVISIBILITY].backColor, 100);
        }
    }
    return autoID;
}

boolean projectileReflects(const creature *attacker, const creature *defender) {
    short prob;
    fixpt netReflectionLevel;

    // immunity armor always reflects its vorpal enemy's projectiles
    if (defender == &player && rogue.armor && (rogue.armor->flags & ITEM_RUNIC) && rogue.armor->enchant2 == A_IMMUNITY
        && monsterIsInClass(attacker, rogue.armor->vorpalEnemy)
        && monstersAreEnemies(attacker, defender)) {

        return true;
    }

    if (defender == &player && rogue.armor && (rogue.armor->flags & ITEM_RUNIC) && rogue.armor->enchant2 == A_REFLECTION) {
        netReflectionLevel = netEnchant(rogue.armor);
    } else {
        netReflectionLevel = 0;
    }

    if (defender && (defender->info.abilityFlags & MA_REFLECT_100)) {
        return true;
    }

    if (defender && (defender->info.flags & MONST_REFLECT_50)) {
        netReflectionLevel += 4 * FP_FACTOR;
    }

    if (netReflectionLevel <= 0) {
        return false;
    }

    prob = reflectionChance(netReflectionLevel);

    return rand_percent(prob);
}

// Alters listOfCoordinates to describe reflected path,
// which diverges from the existing path at kinkCell,
// and then returns the path length of the reflected path.
short reflectBolt(short targetX, short targetY, pos listOfCoordinates[], short kinkCell, boolean retracePath) {
    boolean needRandomTarget = (targetX < 0 || targetY < 0
                        || (targetX == listOfCoordinates[kinkCell].x && targetY == listOfCoordinates[kinkCell].y));

    short finalLength;
    if (retracePath) {
        // if reflecting back at caster, follow precise trajectory until we reach the caster
        for (int k = 1; k <= kinkCell && kinkCell + k < MAX_BOLT_LENGTH; k++) {
            listOfCoordinates[kinkCell + k] = listOfCoordinates[kinkCell - k];
        }

        // Calculate a new "extension" path, with an origin at the caster, and a destination at
        // the caster's location translated by the vector from the reflection point to the caster.
        //
        // For example, if the player is at (0,0), and the caster is at (2,3), then the newpath
        // is from (2,3) to (4,6):
        // (2,3) + ((2,3) - (0,0)) = (4,6).

        pos origin = listOfCoordinates[2 * kinkCell];
        pos target = (pos){
            .x = targetX + (targetX - listOfCoordinates[kinkCell].x),
            .y = targetY + (targetY - listOfCoordinates[kinkCell].y)
        };

        pos newPath[DCOLS];
        // (NULL because the reflected bolt is not under the caster's control, so its path should not be tuned)
        const short newPathLength = getLineCoordinates(newPath, origin, target, NULL);

        for (int k=0; k<=newPathLength; k++) {
            listOfCoordinates[2 * kinkCell + k + 1] = newPath[k];
        }
        finalLength = 2 * kinkCell + newPathLength + 1;
    } else {
        short failsafe = 50;
        pos newPath[DCOLS];
        int newPathLength;
        do {
            pos target;
            if (needRandomTarget) {
                // pick random target
                target = perimeterCoords(rand_range(0, 39));
                target.x += listOfCoordinates[kinkCell].x;
                target.y += listOfCoordinates[kinkCell].y;
            } else {
                target = (pos){ .x = targetX, .y = targetY };
            }
            newPathLength = getLineCoordinates(newPath, listOfCoordinates[kinkCell], target, NULL);
            if (newPathLength > 0
                && !cellHasTerrainFlag(newPath[0], (T_OBSTRUCTS_VISION | T_OBSTRUCTS_PASSABILITY))) {

                needRandomTarget = false;
            }
        } while (needRandomTarget && --failsafe);

        for (int k = 0; k < newPathLength; k++) {
            listOfCoordinates[kinkCell + k + 1] = newPath[k];
        }

        finalLength = kinkCell + newPathLength + 1;
    }

    listOfCoordinates[finalLength] = INVALID_POS;
    return finalLength;
}

// Update stuff that promotes without keys so players can't abuse item libraries with blinking/haste shenanigans
void checkForMissingKeys(short x, short y) {
    short layer;

    if (cellHasTMFlag((pos){ x, y }, TM_PROMOTES_WITHOUT_KEY) && !keyOnTileAt((pos){ x, y })) {
        for (layer = 0; layer < NUMBER_TERRAIN_LAYERS; layer++) {
            if (tileCatalog[pmap[x][y].layers[layer]].mechFlags & TM_PROMOTES_WITHOUT_KEY) {
                promoteTile(x, y, layer, false);
            }
        }
    }
}

static void beckonMonster(creature *monst, pos to, short numCoordinates, pos coordinates[]) {
    bolt theBolt = boltCatalog[BOLT_BLINKING];

    pos from = monst->loc;
    theBolt.magnitude = max(1, (distanceBetween(to, from) - 2) / 2);
    zapBeckoning(from, to, &theBolt, false, numCoordinates, coordinates);

    // Free a captive after it moves, so it drops its item where it lands.
    if ((monst->bookkeepingFlags & MB_CAPTIVE) && !(monst->bookkeepingFlags & MB_IS_DYING)) {
        freeCaptive(monst);
    }

    if (monst->ticksUntilTurn < player.attackSpeed+1) {
        monst->ticksUntilTurn = player.attackSpeed+1;
    }
}

enum boltEffects boltEffectForItem(const item *theItem) {
    if (theItem->category & (STAFF | WAND)) {
        return boltCatalog[tableForItemCategory(theItem->category)[theItem->kind].power].boltEffect;
    } else {
        return BE_NONE;
    }
}

enum boltType boltForItem(const item *theItem) {
    if (theItem->category & (STAFF | WAND)) {
        return tableForItemCategory(theItem->category)[theItem->kind].power;
    } else {
        return 0;
    }
}

// Called on each space of the bolt's flight.
// Returns true if the bolt terminates here.
// Caster can be null.
// Pass in true for boltInView if any part of the bolt is currently visible to the player.
// Pass in true for alreadyReflected if the bolt has already reflected off of something.
// If the effect is visible enough for the player to identify the shooting item,
// *autoID will be set to true. (AutoID can be null.)
// If the effect causes the level's lighting or vision to change, *lightingChanged
// will be set to true. (LightingChanged can be null.)
// `numCoordinates` and `coordinates` should be the full list of coordinates for the bolt (only
// needed for beckoning).
static boolean updateBolt(bolt *theBolt, creature *caster, short x, short y,
                   boolean boltInView, boolean alreadyReflected,
                   boolean *autoID, boolean *lightingChanged,
                   short numCoordinates, pos coordinates[]) {
    char buf[COLS * 2], monstName[COLS], monstAcc[COLS], boltName[COLS];
    creature *monst; // Creature being hit by the bolt, if any.
    creature *newMonst; // Utility variable for plenty
    boolean terminateBolt = false;
    boolean negated = false;

    if (lightingChanged) {
        *lightingChanged = false;
    }

    // Handle collisions with monsters.

    monst = monsterAtLoc((pos){ x, y });
    if (monst && !(monst->bookkeepingFlags & MB_SUBMERGED)) {
        monsterName(monstName, monst, true, RU_NOM);

        switch(theBolt->boltEffect) {
            case BE_ATTACK:
                if (!cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_PASSABILITY)
                    || (monst->info.flags & MONST_ATTACKABLE_THRU_WALLS)) {

                    attack(caster, monst, false);
                    if (autoID) {
                        *autoID = true;
                    }
                }
                break;
            case BE_DAMAGE:
                if (autoID) {
                    *autoID = true;
                }
                // Check paladin feat before creatureState is changed in inflictDamage()
                if (monst && caster == &player) {
                    if (((theBolt->flags & BF_FIERY) && !(monst->status[STATUS_IMMUNE_TO_FIRE] > 0 ))
                        || (theBolt->flags & BF_ELECTRIC)) {
                        handlePaladinFeat(monst);
                    }
                }
                if (((theBolt->flags & BF_FIERY) && monst->status[STATUS_IMMUNE_TO_FIRE] > 0)
                    || (monst->info.flags & MONST_INVULNERABLE)) {

                    if (canSeeMonster(monst)) {
                        ruPhraseCase(boltName, theBolt->name, RU_ACC);
                        sprintf(buf, "%s не замеча%s %s",
                                monstName,
                                (monst == &player ? "ешь" : "ет"),
                                boltName);
                        combatMessage(buf, 0);
                    }
                } else if (inflictDamage(caster, monst, staffDamage(theBolt->magnitude * FP_FACTOR), theBolt->backColor, false)) {
                    // killed monster
                    if (player.currentHP <= 0) {
                        killCreature(monst, false);
                        if (caster == &player) {
                            ruForms reflected;
                            ruCountForms(1, false, RU_INS, &reflected);
                            ruPhrase(boltName, "", "отражённый", "", theBolt->name, &reflected);
                            sprintf(buf, "Убит %s", boltName);
                            gameOver(buf, true);
                        }
                        terminateBolt = true;
                        return true;
                    }
                    if (boltInView || canSeeMonster(monst)) {
                        monsterName(monstAcc, monst, true, RU_ACC);
                        sprintf(buf, "%s %s %s",
                                theBolt->name,
                                ((monst->info.flags & MONST_INANIMATE) ? "уничтожает" : "убивает"),
                                monstAcc);
                        combatMessage(buf, messageColorFromVictim(monst));
                    } else {
                        sprintf(buf, "ты слышишь, как %s %s", monstName, ((monst->info.flags & MONST_INANIMATE) ? "разрушается" : "погибает"));
                        combatMessage(buf, 0);
                    }
                    killCreature(monst, false);
                } else {
                    // monster lives
                    if (monst->creatureMode != MODE_PERM_FLEEING
                        && monst->creatureState != MONSTER_ALLY
                        && monst->creatureState != MONSTER_FLEEING) {

                        monst->creatureState = MONSTER_TRACKING_SCENT;
                    }
                    if (boltInView) {
                        monsterName(monstAcc, monst, true, RU_ACC);
                        sprintf(buf, "%s поражает %s",
                                theBolt->name,
                                monstAcc);
                        combatMessage(buf, messageColorFromVictim(monst));
                    }
                    if (theBolt->flags & BF_FIERY) {
                        exposeCreatureToFire(monst);
                    }
                    if (!alreadyReflected
                        || caster != &player) {
                        moralAttack(caster, monst);
                        splitMonster(monst, caster);
                    }
                }
                if (theBolt->flags & BF_FIERY) {
                    exposeTileToFire(x, y, true); // burninate
                }
                break;
            case BE_TELEPORT:
                if (!(monst->info.flags & MONST_IMMOBILE)) {
                    teleport(monst, INVALID_POS, false);
                    if ((monst->bookkeepingFlags & MB_CAPTIVE) && !(monst->bookkeepingFlags & MB_IS_DYING)) {
                        freeCaptive(monst);
                    }
                }
                break;
            case BE_BECKONING:
                if (!(monst->info.flags & MONST_IMMOBILE)
                    && caster
                    && distanceBetween(caster->loc, monst->loc) > 1) {

                    if (canSeeMonster(monst) && autoID) {
                        *autoID = true;
                    }
                    beckonMonster(monst, caster->loc, numCoordinates, coordinates);
                    if (canSeeMonster(monst) && autoID) {
                        *autoID = true;
                    }
                }
                break;
            case BE_SLOW:
                slow(monst, theBolt->magnitude * 5);
                if (boltCatalog[BOLT_SLOW].backColor) {
                    flashMonster(monst, boltCatalog[BOLT_SLOW].backColor, 100);
                }
                if (autoID) {
                    *autoID = true;
                }
                break;
            case BE_HASTE:
                haste(monst, staffHasteDuration(theBolt->magnitude * FP_FACTOR));
                if (boltCatalog[BOLT_HASTE].backColor) {
                    flashMonster(monst, boltCatalog[BOLT_HASTE].backColor, 100);
                }
                if (autoID) {
                    *autoID = true;
                }
                break;
            case BE_POLYMORPH:
                if (polymorph(monst)) {
                    if (!monst->status[STATUS_INVISIBLE]) {
                        if (autoID) {
                            *autoID = true;
                        }
                    }
                }
                break;
            case BE_INVISIBILITY:
                if (imbueInvisibility(monst, theBolt->magnitude * 15) && autoID) {
                    *autoID = true;
                }
                break;
            case BE_DOMINATION:
                if (monst != &player && !(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                    if (rand_percent(wandDominate(monst))) {
                        // domination succeeded
                        monst->status[STATUS_DISCORDANT] = 0;
                        becomeAllyWith(monst);
                        //refreshSideBar(-1, -1, false);
                        refreshDungeonCell(monst->loc);
                        if (canSeeMonster(monst)) {
                            if (autoID) {
                                *autoID = true;
                            }
                            sprintf(buf, "%s подчиняется твоей воле!", monstName);
                            message(buf, 0);
                            if (boltCatalog[BOLT_DOMINATION].backColor) {
                                flashMonster(monst, boltCatalog[BOLT_DOMINATION].backColor, 100);
                            }
                        }
                    } else if (canSeeMonster(monst)
                        && monst->currentHP < monst->info.maxHP) {
                        if (autoID) {
                            *autoID = true;
                        }
                        sprintf(buf, "%s противится подчинению.", monstName);
                        message(buf, 0);
                    }
                }
                break;
            case BE_NEGATION:
                negated = negate(monst);
                if (boltCatalog[BOLT_NEGATION].backColor) {
                    flashMonster(monst, boltCatalog[BOLT_NEGATION].backColor, 100);
                }
                if (negated && autoID && canSeeMonster(monst)) {
                    *autoID = true;
                }

                break;
            case BE_EMPOWERMENT:
                if (monst != &player
                    && !(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {

                    empowerMonster(monst);
                    createFlare(monst->loc.x, monst->loc.y, EMPOWERMENT_LIGHT);
                    if (canSeeMonster(monst) && autoID) {
                        *autoID = true;
                    }
                }
                break;
            case BE_POISON:
                if (!(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                    addPoison(monst, staffPoison(theBolt->magnitude * FP_FACTOR), 1);
                    if (canSeeMonster(monst)) {
                        if (boltCatalog[BOLT_POISON].backColor) {
                            flashMonster(monst, boltCatalog[BOLT_POISON].backColor, 100);
                        }
                        if (autoID) {
                            *autoID = true;
                        }
                        if (monst != &player) {
                            sprintf(buf, "%s выглядит %s больн%s",
                                    monstName,
                                    (monst->status[STATUS_POISONED] * monst->poisonAmount >= monst->currentHP && !player.status[STATUS_HALLUCINATING] ? "смертельно" : "очень"),
                                    (monsterGender(monst) == RU_FEM ? "ой" : "ым"));
                            combatMessage(buf, messageColorFromVictim(monst));
                        }
                    }
                }
                break;
            case BE_ENTRANCEMENT:
                if (monst == &player) {
                    flashMonster(monst, &confusionGasColor, 100);
                    monst->status[STATUS_CONFUSED] = staffEntrancementDuration(theBolt->magnitude * FP_FACTOR);
                    monst->maxStatus[STATUS_CONFUSED] = max(monst->status[STATUS_CONFUSED], monst->maxStatus[STATUS_CONFUSED]);
                    message("заряд попадает в тебя, и ты внезапно теряешь ориентацию.", REQUIRE_ACKNOWLEDGMENT);
                    if (autoID) {
                        *autoID = true;
                    }
                } else if (!(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                    monst->status[STATUS_ENTRANCED] = monst->maxStatus[STATUS_ENTRANCED] = staffEntrancementDuration(theBolt->magnitude * FP_FACTOR);
                    wakeUp(monst);
                    if (canSeeMonster(monst)) {
                        if (boltCatalog[BOLT_ENTRANCEMENT].backColor) {
                            flashMonster(monst, boltCatalog[BOLT_ENTRANCEMENT].backColor, 100);
                        }
                        if (autoID) {
                            *autoID = true;
                        }
                        sprintf(buf, "%s впадает в транс!", monstName);
                        message(buf, 0);
                    }
                }
                break;
            case BE_HEALING: {
                boolean wasAtFullHealth = (monst->currentHP >= monst->info.maxHP);
                heal(monst, theBolt->magnitude * 10, false);
                if (canSeeMonster(monst) && !wasAtFullHealth) {
                    if (autoID) {
                        *autoID = true;
                    }
                }
                break;
            }
            case BE_PLENTY:
                if (!(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                    newMonst = cloneMonster(monst, true, true);
                    if (newMonst) {
                        monst->currentHP = (monst->currentHP + 1) / 2;
                        newMonst->currentHP = (newMonst->currentHP + 1) / 2;
                        if (boltCatalog[BOLT_PLENTY].backColor) {
                            flashMonster(monst, boltCatalog[BOLT_PLENTY].backColor, 100);
                            flashMonster(newMonst, boltCatalog[BOLT_PLENTY].backColor, 100);
                        }
                        if (autoID) {
                            *autoID = true;
                        }
                    }
                }
                break;
            case BE_DISCORD:
                if (!(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                    monst->status[STATUS_DISCORDANT] = monst->maxStatus[STATUS_DISCORDANT] = max(staffDiscordDuration(theBolt->magnitude * FP_FACTOR),
                                                                                                 monst->status[STATUS_DISCORDANT]);
                    if (canSeeMonster(monst)) {
                        if (boltCatalog[BOLT_DISCORD].backColor) {
                            flashMonster(monst, boltCatalog[BOLT_DISCORD].backColor, 100);
                        }
                        if (autoID) {
                            *autoID = true;
                        }
                    }
                }
                break;
            case BE_SHIELDING:
                if (staffProtection(theBolt->magnitude * FP_FACTOR) > monst->status[STATUS_SHIELDED]) {
                    monst->status[STATUS_SHIELDED] = staffProtection(theBolt->magnitude * FP_FACTOR);
                }
                monst->maxStatus[STATUS_SHIELDED] = monst->status[STATUS_SHIELDED];
                if (boltCatalog[BOLT_SHIELDING].backColor) {
                    flashMonster(monst, boltCatalog[BOLT_SHIELDING].backColor, 100);
                }
                if (autoID) {
                    *autoID = true;
                }
                break;
            default:
                break;
        }

        if (!(theBolt->flags & BF_PASSES_THRU_CREATURES)) {
            terminateBolt = true;
        }
    }

    // Handle ordinary bolt updates that aren't dependent on hitting a creature.
    switch (theBolt->boltEffect) {
        case BE_BLINKING:
            if (caster == &player) {
                player.loc.x = x;
                player.loc.y = y;
                if (lightingChanged) {
                    *lightingChanged = true;
                }
            }
            break;
        default:
            break;
    }

    if (theBolt->pathDF) {
        spawnDungeonFeature(x, y, &dungeonFeatureCatalog[theBolt->pathDF], true, false);
    }

    if ((theBolt->flags & BF_FIERY)
        && exposeTileToFire(x, y, true)) {

        if (lightingChanged) {
            *lightingChanged = true;
        }
        if (autoID) {
            *autoID = true;
        }
    }

    if ((theBolt->flags & BF_ELECTRIC)
        && exposeTileToElectricity(x, y)) {

        if (lightingChanged) {
            *lightingChanged = true;
        }
        if (autoID) {
            *autoID = true;
        }
    }

    return terminateBolt;
}

// Called when the bolt hits something.
// Caster can be null.
// Pass in true for alreadyReflected if the bolt has already reflected off of something.
// If the effect is visible enough for the player to identify the shooting item,
// *autoID will be set to true. (AutoID can be null.)
static void detonateBolt(bolt *theBolt, creature *caster, short x, short y, boolean *autoID) {
    dungeonFeature feat;
    short i, x2, y2;
    creature *monst;

    const fixpt POW_OBSTRUCTION[] = {
        // 0.8^x, with x from 2 to 40:
        41943, 33554, 26843, 21474, 17179, 13743, 10995, 8796, 7036, 5629, 4503, 3602,
        2882, 2305, 1844, 1475, 1180, 944, 755, 604, 483, 386, 309, 247, 198, 158, 126,
        101, 81, 64, 51, 41, 33, 26, 21, 17, 13, 10, 8, 6, 5};

    switch(theBolt->boltEffect) {
        case BE_OBSTRUCTION:
            feat = dungeonFeatureCatalog[DF_FORCEFIELD];
            feat.probabilityDecrement = max(1, 75 * POW_OBSTRUCTION[min(40, theBolt->magnitude) - 2] / FP_FACTOR);
            spawnDungeonFeature(x, y, &feat, true, false);
            if (autoID) {
                *autoID = true;
            }
            break;
        case BE_CONJURATION:
            for (i = 0; i < (staffBladeCount(theBolt->magnitude * FP_FACTOR)); i++) {
                monst = generateMonster(MK_SPECTRAL_BLADE, true, false);
                monst->loc = getQualifyingPathLocNear((pos){ x, y }, true,
                                         T_DIVIDES_LEVEL & avoidedFlagsForMonster(&(monst->info)) & ~T_SPONTANEOUSLY_IGNITES, HAS_PLAYER,
                                         avoidedFlagsForMonster(&(monst->info)) & ~T_SPONTANEOUSLY_IGNITES, (HAS_PLAYER | HAS_MONSTER | HAS_STAIRS), false);

                // Invalid location (level is full)
                if (posEq(monst->loc, INVALID_POS)) {
                    killCreature(monst, true); // Administrative death
                    break; // Don't conjure any more
                }

                monst->bookkeepingFlags |= (MB_FOLLOWER | MB_BOUND_TO_LEADER | MB_DOES_NOT_TRACK_LEADER);
                monst->bookkeepingFlags &= ~MB_JUST_SUMMONED;
                monst->leader = &player;
                monst->creatureState = MONSTER_ALLY;
                monst->ticksUntilTurn = monst->info.attackSpeed + 1; // So they don't move before the player's next turn.
                pmapAt(monst->loc)->flags |= HAS_MONSTER;
                //refreshDungeonCell(monst->loc);
                fadeInMonster(monst);
            }
            updateVision(true);
            //refreshSideBar(-1, -1, false);
            monst = NULL;
            if (autoID) {
                *autoID = true;
            }
            break;
        case BE_BLINKING:
            if (pmap[x][y].flags & HAS_MONSTER) {
                // We're blinking onto an area already occupied by a submerged monster.
                // Make sure we don't get the shooting monster by accident.
                caster->loc = INVALID_POS; // Will be set back to the destination in a moment.
                monst = monsterAtLoc((pos){ x, y });
                findAlternativeHomeFor(monst, &x2, &y2, true);
                if (x2 >= 0) {
                    // Found an alternative location.
                    monst->loc.x = x2;
                    monst->loc.y = y2;
                    pmap[x][y].flags &= ~HAS_MONSTER;
                    pmap[x2][y2].flags |= HAS_MONSTER;
                } else {
                    // No alternative location?? Hard to imagine how this could happen.
                    // Just bury the monster and never speak of this incident again.
                    killCreature(monst, true);
                    pmap[x][y].flags &= ~HAS_MONSTER;
                    monst = NULL;
                }
            }
            caster->bookkeepingFlags &= ~MB_SUBMERGED;
            pmap[x][y].flags |= (caster == &player ? HAS_PLAYER : HAS_MONSTER);
            caster->loc.x = x;
            caster->loc.y = y;
            // Always break free on blink
            disentangle(caster);
            applyInstantTileEffectsToCreature(caster);
            if (caster == &player) {
                // increase scent turn number so monsters don't sniff around at the old cell like idiots
                rogue.scentTurnNumber += 30;
                // get any items at the destination location
                if (pmapAt(player.loc)->flags & HAS_ITEM) {
                    pickUpItemAt(player.loc);
                }
                updateVision(true);
            }
            if (autoID) {
                *autoID = true;
            }
            break;
        case BE_TUNNELING:
            setUpWaypoints(); // Recompute waypoints based on the new situation.
            break;
    }

    if (theBolt->targetDF) {
        spawnDungeonFeature(x, y, &dungeonFeatureCatalog[theBolt->targetDF], true, false);
    }
}

// returns whether the bolt effect should autoID any staff or wand it came from, if it came from a staff or wand
// For the return bolt for beckoning, `reverseBoltDir` should be true, and `beckonCoordinatesLen`/
// `beckonCoordinates` should specify the list of coordinates for the original beckoning bolt.
//
// Beckoning (from mirrored totems and the wand) is implemented as two bolts, one going from the
// totem/player to the target, and another from the target back to the source, to blink them
// adjacent. However, bolt paths can be asymmetric, and if the return bolt followed a different
// path, it would be possible for the target not to be blinked all the way back to the source
// because it hits an obstacle. This could result in instadeath, as well as unintuitive beckoning
// behavior. To avoid this, for the second bolt, we reuse the path that was computed for the first
// bolt (but reverse the list of coordinates) to make sure the path will be exactly the same.
static boolean zapInner(pos originLoc, pos targetLoc, bolt *theBolt, boolean hideDetails, boolean reverseBoltDir, short beckonCoordinatesLen, pos beckonCoordinates[]) {
    pos listOfCoordinates[MAX_BOLT_LENGTH];
    short i, j, k, x, y, x2, y2, numCells, blinkDistance = 0, boltLength, initialBoltLength, lights[DCOLS][DROWS][3];
    creature *monst = NULL, *shootingMonst;
    char buf[COLS * 2], monstName[COLS], boltName[COLS];
    boolean autoID = false;
    boolean lightingChanged = false;
    boolean fastForward = false;
    boolean alreadyReflected = false;
    boolean boltInView;
    const color *boltColor;
    fixpt boltLightRadius;

    enum displayGlyph theChar;
    color foreColor, backColor, multColor;

    lightSource boltLights[500];
    color boltLightColors[500];

    brogueAssert(originLoc.x != targetLoc.x || originLoc.y != targetLoc.y);
    if (originLoc.x == targetLoc.x && originLoc.y == targetLoc.y) {
        return false;
    }

    x = originLoc.x;
    y = originLoc.y;

    initialBoltLength = boltLength = 5 * theBolt->magnitude;
    if (reverseBoltDir) {
        numCells = -1;
        for (int i = 0; i < beckonCoordinatesLen; i++) {
            if (beckonCoordinates[i].x == originLoc.x && beckonCoordinates[i].y == originLoc.y) {
                numCells = i+1;
                break;
            }
        }

        brogueAssert(numCells > -1);
        for (int i = 0; i < numCells-1; i++) {
            listOfCoordinates[i] = beckonCoordinates[numCells-2-i];
        }
        listOfCoordinates[numCells-1] = targetLoc;
    } else {
        numCells = getLineCoordinates(listOfCoordinates, originLoc, targetLoc, (hideDetails ? &boltCatalog[BOLT_NONE] : theBolt));
    }
    shootingMonst = monsterAtLoc(originLoc);

    if (hideDetails) {
        boltColor = &gray;
    } else {
        boltColor = theBolt->backColor;
    }

    refreshSideBar(-1, -1, false);
    displayCombatText(); // To announce who fired the bolt while the animation plays.

    if (theBolt->boltEffect == BE_BLINKING) {
        if (cellHasTerrainFlag(listOfCoordinates[0], (T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION))
            || ((pmapAt(listOfCoordinates[0])->flags & (HAS_PLAYER | HAS_MONSTER))
                && !(monsterAtLoc(listOfCoordinates[0])->bookkeepingFlags & MB_SUBMERGED))) {
                // shooting blink point-blank into an obstruction does nothing.
                return false;
            }
        theBolt->foreColor = &black;
        theBolt->theChar = shootingMonst->info.displayChar;
        pmapAt(originLoc)->flags &= ~(HAS_PLAYER | HAS_MONSTER);
        refreshDungeonCell(originLoc);
        blinkDistance = theBolt->magnitude * 2 + 1;
        checkForMissingKeys(originLoc.x, originLoc.y);
    }

    if (boltColor) {
        for (i=0; i<initialBoltLength; i++) {
            boltLightColors[i] = *boltColor;
            boltLights[i] = lightCatalog[BOLT_LIGHT_SOURCE];
            boltLights[i].lightColor = &boltLightColors[i];
            boltLightRadius = 50LL * ((3 * FP_FACTOR) + (theBolt->magnitude * FP_FACTOR) * 4/3) * (initialBoltLength - i) / initialBoltLength / FP_FACTOR;
            boltLights[i].lightRadius.lowerBound = boltLights[i].lightRadius.upperBound = boltLightRadius;
            //boltLights[i].lightRadius.lowerBound = boltLights[i].lightRadius.upperBound = 50 * (3 + theBolt->magnitude * 1.33) * (initialBoltLength - i) / initialBoltLength;
            //printf("\nStandard: %i, attempted new: %lli", boltLights[i].lightRadius.lowerBound, boltLightRadius);
        }
    }

    if (theBolt->boltEffect == BE_TUNNELING) {
        tunnelize(originLoc.x, originLoc.y);
    }

    backUpLighting(lights);
    boltInView = true;
    for (i=0; i<numCells; i++) {

        x = listOfCoordinates[i].x;
        y = listOfCoordinates[i].y;

        monst = monsterAtLoc(listOfCoordinates[i]);

        // Handle bolt reflection off of creatures (reflection off of terrain is handled further down).
        if (monst
            && !(theBolt->flags & BF_NEVER_REFLECTS)
            && projectileReflects(shootingMonst, monst)
            && i < MAX_BOLT_LENGTH - max(DCOLS, DROWS)) {

            if (projectileReflects(shootingMonst, monst)) { // if it scores another reflection roll, reflect at caster
                numCells = reflectBolt(originLoc.x, originLoc.y, listOfCoordinates, i, !alreadyReflected);
            } else {
                numCells = reflectBolt(-1, -1, listOfCoordinates, i, false); // otherwise reflect randomly
            }

            alreadyReflected = true;

            if (boltInView) {
                monsterName(monstName, monst, true, RU_NOM);
                ruPhraseCase(boltName, hideDetails ? "заряд" : theBolt->name, RU_ACC);
                sprintf(buf, "%s отража%s %s",
                        monstName,
                        (monst == &player ? "ешь" : "ет"),
                        boltName);
                combatMessage(buf, 0);
            }
            if (monst == &player
                && rogue.armor
                && rogue.armor->enchant2 == A_REFLECTION
                && !(rogue.armor->flags & ITEM_RUNIC_IDENTIFIED)) {

                autoIdentify(rogue.armor);
            }
            continue;
        }

        if (updateBolt(theBolt, shootingMonst, x, y, boltInView, alreadyReflected, &autoID, &lightingChanged, numCells, listOfCoordinates)) {
            break;
        }

        if (lightingChanged) {
            updateVision(true);
            backUpLighting(lights);
        }

        // Update the visual effect of the bolt.
        // First do lighting. This lighting effect is expensive; do it only if the player can see the bolt.
        if (boltInView && boltColor) {
            demoteVisibility();
            restoreLighting(lights);
            for (k = min(i, boltLength + 2); k >= 0; k--) {
                if (k < initialBoltLength) {
                    paintLight(&boltLights[k], listOfCoordinates[i-k].x, listOfCoordinates[i-k].y, false, false);
                }
            }
        }
        boltInView = false;
        updateFieldOfViewDisplay(false, true);
        // Now draw the bolt itself.
        for (k = min(i, boltLength + 2); k >= 0; k--) {
            x2 = listOfCoordinates[i-k].x;
            y2 = listOfCoordinates[i-k].y;
            if (playerCanSeeOrSense(x2, y2)) {
                if (!fastForward) {
                    getCellAppearance((pos){ x2, y2 }, &theChar, &foreColor, &backColor);
                    if (boltColor) {
                        applyColorAugment(&foreColor, boltColor, max(0, 100 - k * 100 / (boltLength)));
                        applyColorAugment(&backColor, boltColor, max(0, 100 - k * 100 / (boltLength)));
                    }
                    const boolean displayChar = (k == 0 || (theBolt->flags & BF_DISPLAY_CHAR_ALONG_LENGTH));
                    if (displayChar) {
                        if (theBolt->foreColor) {
                            foreColor = *(theBolt->foreColor);
                        }
                        if (theBolt->theChar) {
                            theChar = theBolt->theChar;
                        }
                    }
                    if (displayChar
                        && theBolt->foreColor
                        && theBolt->theChar) {

                        colorMultiplierFromDungeonLight(x2, y2, &multColor);
                        applyColorMultiplier(&foreColor, &multColor);
                        plotCharWithColor(theChar, mapToWindow((pos){ x2, y2 }), &foreColor, &backColor);
                    } else if (boltColor) {
                        plotCharWithColor(theChar, mapToWindow((pos){ x2, y2 }), &foreColor, &backColor);
                    } else if (k == 1
                               && theBolt->foreColor
                               && theBolt->theChar) {

                        refreshDungeonCell((pos){ x2, y2 }); // Clean up the contrail so it doesn't leave a trail of characters.
                    }
                }
                if (playerCanSee(x2, y2)) {
                    // Don't want to let omniscience mode affect boltInView; causes OOS.
                    boltInView = true;
                }
            }
        }
        if (!fastForward && (boltInView || rogue.playbackOmniscience)) {
            fastForward = rogue.playbackFastForward || pauseAnimation(16, PAUSE_BEHAVIOR_DEFAULT);
        }

        if (theBolt->boltEffect == BE_BLINKING) {
            theBolt->magnitude = (blinkDistance - i) / 2 + 1;
            boltLength = theBolt->magnitude * 5;
            for (j=0; j<i; j++) {
                refreshDungeonCell(listOfCoordinates[j]);
            }
            if (i >= blinkDistance) {
                break;
            }
        }

        // Some bolts halt at the square before they hit something.
        if ((theBolt->flags & BF_HALTS_BEFORE_OBSTRUCTION)
            && i + 1 < numCells) {

            x2 = listOfCoordinates[i+1].x;
            y2 = listOfCoordinates[i+1].y;

            if (cellHasTerrainFlag((pos){ x2, y2 }, (T_OBSTRUCTS_VISION | T_OBSTRUCTS_PASSABILITY))) {
                break;
            }

            if (!(theBolt->flags & BF_PASSES_THRU_CREATURES)) {
                monst = monsterAtLoc(listOfCoordinates[i+1]);
                if (monst && !(monst->bookkeepingFlags & MB_SUBMERGED)) {
                    break;
                }
            }
        }

        // Tunnel if we hit a wall.
        if (cellHasTerrainFlag((pos){ x, y }, (T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION))
            && theBolt->boltEffect == BE_TUNNELING
            && tunnelize(x, y)) {

            updateVision(true);
            backUpLighting(lights);
            autoID = true;
            theBolt->magnitude--;
            boltLength = theBolt->magnitude * 5;
            for (j=0; j<i; j++) {
                refreshDungeonCell(listOfCoordinates[j]);
            }
            if (theBolt->magnitude <= 0) {
                refreshDungeonCell(listOfCoordinates[i-1]);
                refreshDungeonCell((pos){ x, y });
                break;
            }
        }

        // Stop when we hit a wall.
        if (cellHasTerrainFlag((pos){ x, y }, (T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION))) {
            break;
        }

        // Does the bolt bounce before hitting a wall?
        // Can happen with a cursed deflection ring or a reflective terrain target, or when shooting a tunneling bolt into an impregnable wall.
        if (i + 1 < numCells
            && !(theBolt->flags & BF_NEVER_REFLECTS)) {

            x2 = listOfCoordinates[i+1].x;
            y2 = listOfCoordinates[i+1].y;
            if (cellHasTerrainFlag((pos){ x2, y2 }, (T_OBSTRUCTS_VISION | T_OBSTRUCTS_PASSABILITY))
                && (projectileReflects(shootingMonst, NULL)
                    || cellHasTMFlag((pos){ x2, y2 }, TM_REFLECTS_BOLTS)
                    || (theBolt->boltEffect == BE_TUNNELING && (pmap[x2][y2].flags & IMPREGNABLE)))
                && i < MAX_BOLT_LENGTH - max(DCOLS, DROWS)) {

                ruPrepPhrase(boltName, "от", tileText(x2, y2), RU_GEN);
                sprintf(buf, "заряд отражается %s", boltName); // boltName is free here: it is rebuilt before each use
                if (projectileReflects(shootingMonst, NULL)) {
                    // If it scores another reflection roll, reflect at caster, unless it's already reflected.
                    numCells = reflectBolt(originLoc.x, originLoc.y, listOfCoordinates, i, !alreadyReflected);
                } else {
                    numCells = reflectBolt(-1, -1, listOfCoordinates, i, false); // Otherwise reflect randomly.
                }
                alreadyReflected = true;
                if (boltInView) {
                    combatMessage(buf, 0);
                }
            }
        }
    }

    if (!fastForward) {
        refreshDungeonCell((pos){ x, y });
        if (i > 0) {
            refreshDungeonCell(listOfCoordinates[i-1]);
        }
    }

    if (pmap[x][y].flags & (HAS_MONSTER | HAS_PLAYER)) {
        monst = monsterAtLoc((pos){ x, y });
        monsterName(monstName, monst, true, RU_NOM);
    } else {
        monst = NULL;
    }

    detonateBolt(theBolt, shootingMonst, x, y, &autoID);

    updateLighting();
    backUpLighting(lights);
    boltInView = true;
    refreshSideBar(-1, -1, false);
    if (boltLength > 0) {
        if (boltColor) {
            // j is where the front tip of the bolt would be if it hadn't collided at i
            for (j=i; j < i + boltLength + 2; j++) { // j can imply a bolt tip position that is off the map

                // dynamic lighting
                if (boltInView) {
                    demoteVisibility();
                    restoreLighting(lights);

                    // k = j-i;
                    // boltLights[k].lightRadius.lowerBound *= 2;
                    // boltLights[k].lightRadius.upperBound *= 2;
                    // boltLights[k].lightColor = &boltImpactColor;

                    for (k = min(j, boltLength + 2); k >= j-i; k--) {
                        if (k < initialBoltLength) {
                            paintLight(&boltLights[k], listOfCoordinates[j-k].x, listOfCoordinates[j-k].y, false, false);
                        }
                    }
                    updateFieldOfViewDisplay(false, true);
                }

                boltInView = false;

                // beam graphic
                // k iterates from the tail tip of the visible portion of the bolt to the head
                for (k = min(j, boltLength + 2); k >= j-i; k--) {
                    if (playerCanSee(listOfCoordinates[j-k].x, listOfCoordinates[j-k].y)) {
                        if (boltColor) {
                            hiliteCell(listOfCoordinates[j-k].x, listOfCoordinates[j-k].y, boltColor, max(0, 100 - k * 100 / (boltLength)), false);
                        }
                        boltInView = true;
                    }
                }

                if (!fastForward && boltInView) {
                    fastForward = rogue.playbackFastForward || pauseAnimation(16, PAUSE_BEHAVIOR_DEFAULT);
                }
            }
        } else if (theBolt->flags & BF_DISPLAY_CHAR_ALONG_LENGTH) {
            for (j = 0; j < i; j++) {
                x2 = listOfCoordinates[j].x;
                y2 = listOfCoordinates[j].y;
                if (playerCanSeeOrSense(x2, y2)) {
                    refreshDungeonCell((pos){ x2, y2 });
                }
            }
        }
    }
    return autoID;
}

// Wrapper around `zapInner` that omits parameters only needed for beckoning
boolean zap(pos originLoc, pos targetLoc, bolt *theBolt, boolean hideDetails) {
    return zapInner(originLoc, targetLoc, theBolt, hideDetails, false, -1, NULL);
}

boolean zapBeckoning(pos originLoc, pos targetLoc, bolt *theBolt, boolean hideDetails, short numCoordinates, pos coordinates[]) {
    return zapInner(originLoc, targetLoc, theBolt, hideDetails, true, numCoordinates, coordinates);
}

/// @brief Checks if an item is known to be of the given magic polarity
/// @param theItem the item to check
/// @param magicPolarity the magic polarity (-1 for bad, 1 for good)
/// @return true if the player knows the item is of the given magic polarity
static boolean itemMagicPolarityIsKnown(const item *theItem, int magicPolarity) {
    itemTable *table = tableForItemCategory(theItem->category);

    if ((theItem && (theItem->flags & (ITEM_MAGIC_DETECTED | ITEM_IDENTIFIED)))
        || (table && (table[theItem->kind].identified || table[theItem->kind].magicPolarityRevealed))) {

            return itemMagicPolarity(theItem) == magicPolarity;
    }
    return false;
}

/// @brief Checks if a monster is a valid auto-target when the player is using a staff/wand or throwing something.
/// @param monst The monster
/// @param theItem The staff, wand, throwing weapon, or bad/unknown potion
/// @param targetingMode The auto-target mode. Are we throwing or using that staff/wand?
/// @return True if the monster can be auto-targeted
static boolean canAutoTargetMonster(const creature *monst, const item *theItem, enum autoTargetMode targetingMode) {

    boolean throw = targetingMode == AUTOTARGET_MODE_THROW;
    boolean use = targetingMode == AUTOTARGET_MODE_USE_STAFF_OR_WAND;

    if (!monst || !theItem
        || (!throw && !use)
        || monst->depth != rogue.depthLevel
        || (monst->bookkeepingFlags & MB_IS_DYING)
        || (use && (theItem->category != STAFF) && (theItem->category != WAND))
        || (throw && (theItem->category != POTION) && (theItem->category != WEAPON))
        || (throw && (theItem->category == WEAPON) && !itemIsThrowingWeapon(theItem))
        || (throw && (theItem->category == WEAPON) && (monst->info.flags & MONST_INVULNERABLE))
        || (throw && (theItem->category == POTION) && itemMagicPolarityIsKnown(theItem, MAGIC_POLARITY_BENEVOLENT))
        || !canSeeMonster(monst)
        || !openPathBetween(player.loc, monst->loc)
        // When hallucinating but not telepathic, don't target creatures whose appearance changes.
        || (player.status[STATUS_HALLUCINATING] && !player.status[STATUS_TELEPATHIC]
            && !(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE)))) {
        return false;
    }

    boolean isAlly = monstersAreTeammates(&player, monst) || (monst->bookkeepingFlags & MB_CAPTIVE);
    boolean isEnemy = !isAlly;
    boolean itemKindIsKnown = tableForItemCategory(theItem->category)[theItem->kind].identified;

    if (throw) { // we are throwing a throwing weapon or a bad/unknown potion
        if (theItem->category == WEAPON) {
            if ((theItem->kind == INCENDIARY_DART && monst->status[STATUS_IMMUNE_TO_FIRE])
                || (theItem->kind != INCENDIARY_DART && (monst->info.flags & MONST_IMMUNE_TO_WEAPONS))) {
                return false;
            }
        }
        if (itemKindIsKnown && theItem->category == POTION) {
            if ((theItem->kind == POTION_INCINERATION && monst->status[STATUS_IMMUNE_TO_FIRE])
                || ((monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))
                    && (theItem->kind == POTION_CONFUSION || theItem->kind == POTION_POISON))) {
                return false;
            }
        }
        return isEnemy;
    }

    // If we got this far we're using a staff or wand
    // Don't target enemies that always reflect bolts (stone/winged guardian, non-negated mirrored totem)
    if (isEnemy && (monst->info.abilityFlags & MA_REFLECT_100)) {
        return false;
    }

    bolt theBolt = boltCatalog[tableForItemCategory(theItem->category)[theItem->kind].power];
    boolean magicPolarityIsKnownBenevolent = itemMagicPolarityIsKnown(theItem, MAGIC_POLARITY_BENEVOLENT);
    boolean magicPolarityIsKnownMalevolent = itemMagicPolarityIsKnown(theItem, MAGIC_POLARITY_MALEVOLENT);
    boolean magicPolarityIsKnown = magicPolarityIsKnownBenevolent || magicPolarityIsKnownMalevolent;

    // todo: logic consolidation with this function, specificallyValidBoltTarget, and the monster details screen
    // to show what effect (or not) the bolt will have
    if (itemKindIsKnown) {
        if ((theBolt.forbiddenMonsterFlags & monst->info.flags)
            || (isEnemy && theBolt.boltEffect == BE_DOMINATION && (wandDominate(monst) <= 0))
            || (isEnemy && theBolt.boltEffect == BE_BECKONING && (distanceBetween(player.loc, monst->loc) <= 1))
            || (isEnemy && theBolt.boltEffect == BE_DAMAGE && (theBolt.flags & BF_FIERY) && monst->status[STATUS_IMMUNE_TO_FIRE])
            || (isAlly && theBolt.boltEffect == BE_HEALING && !(monst->info.flags & MONST_REFLECT_50)
                && (monst->currentHP >= monst->info.maxHP))) {
            return false;
        } else if (isEnemy && theBolt.boltEffect == BE_NEGATION) {
            return negationWillAffectMonster(monst, true);
        } else if (isEnemy && theBolt.boltEffect == BE_TUNNELING && (monst->info.flags & MONST_ATTACKABLE_THRU_WALLS)) {
            return true;
        } else if (((isAlly && (theBolt.flags & BF_TARGET_ALLIES)) || (isEnemy && (theBolt.flags & BF_TARGET_ENEMIES)))) {
            return true;
        }
    } else if (magicPolarityIsKnown) {
        if ((isEnemy && magicPolarityIsKnownBenevolent)
            || isAlly && magicPolarityIsKnownMalevolent) {
            return true;
        }
    } else if (isEnemy) { // both the kind and magic polarity are unknown
        return true;
    }

    return false;
}

// Relies on the sidebar entity list. If one is already selected, select the next qualifying. Otherwise, target the first qualifying.
boolean nextTargetAfter(const item *theItem,
                        pos *returnLoc,
                        pos targetLoc,
                        enum autoTargetMode targetMode,
                        boolean reverseDirection) {

    if (targetMode == AUTOTARGET_MODE_NONE) {
        return false;
    }
    short selectedIndex = 0;
    pos deduplicatedTargetList[ROWS];

    int targetCount = 0;
    for (int i=0; i<ROWS; i++) {
        if (isPosInMap(rogue.sidebarLocationList[i])) {
            if (targetCount == 0 || !posEq(deduplicatedTargetList[targetCount-1], rogue.sidebarLocationList[i])) {

                deduplicatedTargetList[targetCount] = rogue.sidebarLocationList[i];
                if (posEq(rogue.sidebarLocationList[i], targetLoc)) {
                    selectedIndex = targetCount;
                }
                targetCount++;
            }
        }
    }
    for (int i = reverseDirection ? targetCount - 1 : 0; reverseDirection ? i >= 0 : i < targetCount; reverseDirection ? i-- : i++) {
        const int n = (selectedIndex + i) % targetCount;
        pos newLoc = (pos) {deduplicatedTargetList[n].x, deduplicatedTargetList[n].y};
        if ((!posEq(newLoc, player.loc) || (posEq(newLoc, player.loc) && targetMode == AUTOTARGET_MODE_EXPLORE && itemAtLoc(player.loc)))
            && (!posEq(newLoc, targetLoc))
            && ((targetMode == AUTOTARGET_MODE_EXPLORE) || openPathBetween(player.loc, newLoc))) {

            brogueAssert(coordinatesAreInMap(newLoc.x, newLoc.y));
            brogueAssert(n >= 0 && n < targetCount);
            creature *const monst = monsterAtLoc(newLoc);
            if ((monst && canAutoTargetMonster(monst, theItem, targetMode))
                || (targetMode == AUTOTARGET_MODE_EXPLORE)) {

                *returnLoc = newLoc;
                return true;
            }
        }
    }
    return false;
}

// Returns how far it went before hitting something.
static short hiliteTrajectory(const pos coordinateList[DCOLS], short numCells, boolean eraseHiliting, const bolt *theBolt, const color *hiliteColor) {
    short x, y, i;
    creature *monst;

    boolean isFiery = theBolt && (theBolt->flags & BF_FIERY);
    boolean isTunneling = theBolt && (theBolt->boltEffect == BE_TUNNELING);
    boolean passThroughMonsters = theBolt && (theBolt->flags & BF_PASSES_THRU_CREATURES);

    for (i=0; i<numCells; i++) {
        x = coordinateList[i].x;
        y = coordinateList[i].y;
        if (eraseHiliting) {
            refreshDungeonCell((pos){ x, y });
        } else {
            hiliteCell(x, y, hiliteColor, 20, true);
        }

        if (!(pmap[x][y].flags & DISCOVERED)) {
            if (isTunneling) {
                continue;
            } else {
                break;
            }
        } else if (!passThroughMonsters && pmap[x][y].flags & (HAS_MONSTER)
                   && (playerCanSee(x, y) || player.status[STATUS_TELEPATHIC])) {
            monst = monsterAtLoc((pos){ x, y });
            if (!(monst->bookkeepingFlags & MB_SUBMERGED)
                && !monsterIsHidden(monst, &player)) {

                i++;
                break;
            }
        } else if (cellHasTerrainFlag((pos){ x, y }, T_IS_FLAMMABLE) && isFiery) {
            continue;
        } else if (isTunneling && cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_PASSABILITY) && (pmap[x][y].flags & IMPREGNABLE)
                || !isTunneling && cellHasTerrainFlag((pos){ x, y }, (T_OBSTRUCTS_VISION | T_OBSTRUCTS_PASSABILITY))) {
            i++;
            break;
        }
    }
    return i;
}

// Event is optional. Returns true if the event should be executed by the parent function.
boolean moveCursor(boolean *targetConfirmed,
                   boolean *canceled,
                   boolean *tabKey,
                   pos *targetLoc,
                   rogueEvent *event,
                   buttonState *state,
                   boolean colorsDance,
                   boolean keysMoveCursor,
                   boolean targetCanLeaveMap) {
    signed long keystroke;
    short moveIncrement;
    short buttonInput;
    boolean cursorMovementCommand, again, movementKeystroke, sidebarHighlighted;
    rogueEvent theEvent;
    short oldRNG;

    rogue.cursorLoc = *targetLoc;

    *targetConfirmed = *canceled = *tabKey = false;
    sidebarHighlighted = false;

    do {
        again = false;
        cursorMovementCommand = false;
        movementKeystroke = false;

        oldRNG = rogue.RNG;
        rogue.RNG = RNG_COSMETIC;
        //assureCosmeticRNG;

        if (state) { // Also running a button loop.
            screenDisplayBuffer dbuf;
            clearDisplayBuffer(&dbuf);
            drawButtonsInState(state, &dbuf);

            const SavedDisplayBuffer rbuf = saveDisplayBuffer();
            // Update the display.
            overlayDisplayBuffer(&dbuf);

            // Get input.
            nextBrogueEvent(&theEvent, false, colorsDance, true);

            // Process the input.
            buttonInput = processButtonInput(state, NULL, &theEvent);

            if (buttonInput != -1) {
                state->buttonDepressed = state->buttonFocused = -1;
            }

            // Revert the display.
            restoreDisplayBuffer(&rbuf);

        } else { // No buttons to worry about.
            nextBrogueEvent(&theEvent, false, colorsDance, true);
        }
        restoreRNG;

        if (theEvent.eventType == MOUSE_UP || theEvent.eventType == MOUSE_ENTERED_CELL) {
            if (theEvent.param1 >= 0
                && theEvent.param1 < mapToWindowX(0)
                && theEvent.param2 >= 0
                && theEvent.param2 < ROWS - 1
                && isPosInMap(rogue.sidebarLocationList[theEvent.param2])) {

                // If the cursor is on an entity in the sidebar.
                rogue.cursorLoc = rogue.sidebarLocationList[theEvent.param2];
                sidebarHighlighted = true;
                cursorMovementCommand = true;
                refreshSideBar(rogue.cursorLoc.x, rogue.cursorLoc.y, false);
                if (theEvent.eventType == MOUSE_UP) {
                    *targetConfirmed = true;
                }
            } else if (coordinatesAreInMap(windowToMapX(theEvent.param1), windowToMapY(theEvent.param2))
                       || targetCanLeaveMap && theEvent.eventType != MOUSE_UP) {

                // If the cursor is in the map area, or is allowed to leave the map and it isn't a click.
                if (theEvent.eventType == MOUSE_UP
                    && !theEvent.shiftKey
                    && (theEvent.controlKey || (rogue.cursorLoc.x == windowToMapX(theEvent.param1) && rogue.cursorLoc.y == windowToMapY(theEvent.param2)))) {

                    *targetConfirmed = true;
                }
                rogue.cursorLoc.x = windowToMapX(theEvent.param1);
                rogue.cursorLoc.y = windowToMapY(theEvent.param2);
                cursorMovementCommand = true;
            } else {
                cursorMovementCommand = false;
                again = theEvent.eventType != MOUSE_UP;
            }
        } else if (theEvent.eventType == KEYSTROKE) {
            keystroke = theEvent.param1;
            moveIncrement = ( (theEvent.controlKey || theEvent.shiftKey) ? 5 : 1 );
            stripShiftFromMovementKeystroke(&keystroke);
            switch(keystroke) {
                case LEFT_ARROW:
                case LEFT_KEY:
                case NUMPAD_4:
                    if (keysMoveCursor && rogue.cursorLoc.x > 0) {
                        rogue.cursorLoc.x -= moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case RIGHT_ARROW:
                case RIGHT_KEY:
                case NUMPAD_6:
                    if (keysMoveCursor && rogue.cursorLoc.x < DCOLS - 1) {
                        rogue.cursorLoc.x += moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case UP_ARROW:
                case UP_KEY:
                case NUMPAD_8:
                    if (keysMoveCursor && rogue.cursorLoc.y > 0) {
                        rogue.cursorLoc.y -= moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case DOWN_ARROW:
                case DOWN_KEY:
                case NUMPAD_2:
                    if (keysMoveCursor && rogue.cursorLoc.y < DROWS - 1) {
                        rogue.cursorLoc.y += moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case UPLEFT_KEY:
                case NUMPAD_7:
                    if (keysMoveCursor && rogue.cursorLoc.x > 0 && rogue.cursorLoc.y > 0) {
                        rogue.cursorLoc.x -= moveIncrement;
                        rogue.cursorLoc.y -= moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case UPRIGHT_KEY:
                case NUMPAD_9:
                    if (keysMoveCursor && rogue.cursorLoc.x < DCOLS - 1 && rogue.cursorLoc.y > 0) {
                        rogue.cursorLoc.x += moveIncrement;
                        rogue.cursorLoc.y -= moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case DOWNLEFT_KEY:
                case NUMPAD_1:
                    if (keysMoveCursor && rogue.cursorLoc.x > 0 && rogue.cursorLoc.y < DROWS - 1) {
                        rogue.cursorLoc.x -= moveIncrement;
                        rogue.cursorLoc.y += moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case DOWNRIGHT_KEY:
                case NUMPAD_3:
                    if (keysMoveCursor && rogue.cursorLoc.x < DCOLS - 1 && rogue.cursorLoc.y < DROWS - 1) {
                        rogue.cursorLoc.x += moveIncrement;
                        rogue.cursorLoc.y += moveIncrement;
                    }
                    cursorMovementCommand = movementKeystroke = keysMoveCursor;
                    break;
                case TAB_KEY:
                case SHIFT_TAB_KEY:
                case NUMPAD_0:
                    *tabKey = true;
                    break;
                case RETURN_KEY:
                    *targetConfirmed = true;
                    break;
                case ESCAPE_KEY:
                case ACKNOWLEDGE_KEY:
                    *canceled = true;
                    break;
                default:
                    break;
            }
        } else if (theEvent.eventType == RIGHT_MOUSE_UP) {
            // do nothing
        } else {
            again = true;
        }

        if (sidebarHighlighted
            && (!(pmapAt(rogue.cursorLoc)->flags & (HAS_PLAYER | HAS_MONSTER))
                || !canSeeMonster(monsterAtLoc(rogue.cursorLoc)))
            && (!(pmapAt(rogue.cursorLoc)->flags & HAS_ITEM) || !playerCanSeeOrSense(rogue.cursorLoc.x, rogue.cursorLoc.y))
            && (!cellHasTMFlag(rogue.cursorLoc, TM_LIST_IN_SIDEBAR) || !playerCanSeeOrSense(rogue.cursorLoc.x, rogue.cursorLoc.y))) {

            // The sidebar is highlighted but the cursor is not on a visible item, monster or terrain. Un-highlight the sidebar.
            refreshSideBar(-1, -1, false);
            sidebarHighlighted = false;
        }

        if (targetCanLeaveMap && !movementKeystroke) {
            // permit it to leave the map by up to 1 space in any direction if mouse controlled.
            rogue.cursorLoc.x = clamp(rogue.cursorLoc.x, -1, DCOLS);
            rogue.cursorLoc.y = clamp(rogue.cursorLoc.y, -1, DROWS);
        } else {
            rogue.cursorLoc.x = clamp(rogue.cursorLoc.x, 0, DCOLS - 1);
            rogue.cursorLoc.y = clamp(rogue.cursorLoc.y, 0, DROWS - 1);
        }
    } while (again && (!event || !cursorMovementCommand));

    if (event) {
        *event = theEvent;
    }

    if (sidebarHighlighted) {
        // Don't leave the sidebar highlighted when we exit.
        refreshSideBar(-1, -1, false);
        sidebarHighlighted = false;
    }

    *targetLoc = rogue.cursorLoc;

    return !cursorMovementCommand;
}

static pos pullMouseClickDuringPlayback(void) {
    rogueEvent theEvent;

    brogueAssert(rogue.playbackMode);
    nextBrogueEvent(&theEvent, false, false, false);
    return (pos){
        .x = windowToMapX(theEvent.param1),
        .y = windowToMapY(theEvent.param2)
    };
}

/// @brief Allows the player to interactively choose a target location for actions that require a straight line from
/// the player to the target (e.g. throwing an item or using a staff/wand). The best path to the target is determined
/// and highlighted. If possible, an inital target is chosen automatically. The player can cycle through additional
/// targets (if any) with the tab key. Alternatively, the player can manually choose a target.
/// @param returnLoc The location of the chosen target, if any.
/// @param maxDistance The maximum throwing/blinking distance. Used to provide a visual cue to the player.
/// @param targetMode Determines how targets are chosen based on the action (e.g. throw, use staff/wand).
/// @param theItem The staff, wand, or thrown item, if any.
/// @return True if the player selected a target
boolean chooseTarget(pos *returnLoc,
                     short maxDistance,
                     enum autoTargetMode targetMode,
                     const item *theItem) {
    short numCells, i, distance;
    pos coordinates[DCOLS];
    creature *monst;
    boolean canceled, targetConfirmed, tabKey, cursorInTrajectory, focusedOnSomething = false;
    rogueEvent event = {0};
    short oldRNG;
    boolean stopAtTarget = (targetMode == AUTOTARGET_MODE_THROW);
    color trajColor;
    bolt theBolt = boltCatalog[BOLT_NONE];

    // choose the bolt and color to use for highlighting the path to the target
    if (theItem && (targetMode == AUTOTARGET_MODE_USE_STAFF_OR_WAND)
        && ((theItem->category == STAFF) || (theItem->category == WAND))) {

        if (tableForItemCategory(theItem->category)[theItem->kind].identified) {
            theBolt = boltCatalog[boltForItem(theItem)];
            trajColor = (theBolt.backColor == NULL) ? red : *theBolt.backColor;
        } else {
            trajColor = gray;
        }
    } else if (theItem && (targetMode == AUTOTARGET_MODE_THROW)) {
        trajColor = red;
    } else {
        trajColor = white;
    }

    normColor(&trajColor, 100, 10);

    if (rogue.playbackMode) {
        // In playback, pull the next event (a mouseclick) and use that location as the target.
        *returnLoc = pullMouseClickDuringPlayback();
        rogue.cursorLoc = INVALID_POS;
        return true;
    }

    oldRNG = rogue.RNG;
    rogue.RNG = RNG_COSMETIC;

    pos originLoc = player.loc;
    pos oldTargetLoc = player.loc;
    pos targetLoc = player.loc;
    pos newLoc;

    if (theItem && ((targetMode == AUTOTARGET_MODE_USE_STAFF_OR_WAND) || (targetMode == AUTOTARGET_MODE_THROW))) {
        if (canAutoTargetMonster(rogue.lastTarget, theItem, targetMode)) {
            monst = rogue.lastTarget;
        } else {
            if (nextTargetAfter(theItem, &newLoc, targetLoc, targetMode, false)) {
                targetLoc = newLoc;
            }
            monst = monsterAtLoc(targetLoc);
        }
        if (monst) {
            targetLoc = monst->loc;
            refreshSideBar(monst->loc.x, monst->loc.y, false);
            focusedOnSomething = true;
        }
    }

    numCells = getLineCoordinates(coordinates, originLoc, targetLoc, &theBolt);
    if (maxDistance > 0) {
        numCells = min(numCells, maxDistance);
    }
    if (stopAtTarget) {
        numCells = min(numCells, distanceBetween(player.loc, targetLoc));
    }

    targetConfirmed = canceled = tabKey = false;

    do {
        printLocationDescription(targetLoc.x, targetLoc.y);

        if (canceled) {
            refreshDungeonCell(oldTargetLoc);
            hiliteTrajectory(coordinates, numCells, true, &theBolt, &trajColor);
            confirmMessages();
            rogue.cursorLoc = INVALID_POS;
            restoreRNG;
            return false;
        }

        if (tabKey) {
            if (nextTargetAfter(theItem, &newLoc, targetLoc, targetMode, event.shiftKey)) {
                targetLoc = newLoc;
            }
        }

        monst = monsterAtLoc(targetLoc);
        if (monst != NULL && monst != &player && canSeeMonster(monst)) {
            focusedOnSomething = true;
        } else if (playerCanSeeOrSense(targetLoc.x, targetLoc.y)
                   && (pmapAt(targetLoc)->flags & HAS_ITEM) || cellHasTMFlag(targetLoc, TM_LIST_IN_SIDEBAR)) {
            focusedOnSomething = true;
        } else if (focusedOnSomething) {
            refreshSideBar(-1, -1, false);
            focusedOnSomething = false;
        }
        if (focusedOnSomething) {
            refreshSideBar(targetLoc.x, targetLoc.y, false);
        }

        refreshDungeonCell(oldTargetLoc);
        hiliteTrajectory(coordinates, numCells, true, &theBolt, &trajColor);

        if (!targetConfirmed) {
            numCells = getLineCoordinates(coordinates, originLoc, targetLoc, &theBolt);
            if (maxDistance > 0) {
                numCells = min(numCells, maxDistance);
            }

            if (stopAtTarget) {
                numCells = min(numCells, distanceBetween(player.loc, targetLoc));
            }
            distance = hiliteTrajectory(coordinates, numCells, false, &theBolt, &trajColor);
            cursorInTrajectory = false;
            for (i=0; i<distance; i++) {
                if (coordinates[i].x == targetLoc.x && coordinates[i].y == targetLoc.y) {
                    cursorInTrajectory = true;
                    break;
                }
            }
            hiliteCell(targetLoc.x, targetLoc.y, &white, (cursorInTrajectory ? 100 : 35), true);
        }

        oldTargetLoc = targetLoc;
        moveCursor(&targetConfirmed, &canceled, &tabKey, &targetLoc, &event, NULL, false, true, false);
        if (event.eventType == RIGHT_MOUSE_UP) { // Right mouse cancels.
            canceled = true;
        }
    } while (!targetConfirmed);
    if (maxDistance > 0) {
        numCells = min(numCells, maxDistance);
    }
    hiliteTrajectory(coordinates, numCells, true, &theBolt, &trajColor);
    refreshDungeonCell(oldTargetLoc);

    if (posEq(originLoc, targetLoc)) {
        confirmMessages();
        restoreRNG;
        rogue.cursorLoc = INVALID_POS;
        return false;
    }

    monst = monsterAtLoc(targetLoc);
    if (monst && monst != &player && canSeeMonster(monst)) {
        rogue.lastTarget = monst;
    }

    *returnLoc = targetLoc;
    restoreRNG;
    rogue.cursorLoc = INVALID_POS;
    return true;
}

// Returns the number of total, good, or bad item kinds for the given item category. To ignore
// polarity and get the total kinds, pass polarityConstraint = 0.
int itemKindCount(enum itemCategory category, int polarityConstraint) {
    int kindCount = -1, totalKinds, goodKinds;

    switch (category) {
        case SCROLL:
            totalKinds = gameConst->numberScrollKinds;
            goodKinds = gameConst->numberGoodScrollKinds;
            break;
        case POTION:
            totalKinds = gameConst->numberPotionKinds;
            goodKinds = gameConst->numberGoodPotionKinds;
            break;
        case WAND:
            totalKinds = gameConst->numberWandKinds;
            goodKinds = gameConst->numberGoodWandKinds;
            break;
        case STAFF:
            totalKinds = NUMBER_STAFF_KINDS;
            goodKinds = NUMBER_GOOD_STAFF_KINDS;
            break;
        case FOOD:
            totalKinds = NUMBER_FOOD_KINDS;
            goodKinds = 0;
            break;
        case WEAPON:
            totalKinds = NUMBER_WEAPON_KINDS;
            goodKinds = 0;
            break;
        case ARMOR:
            totalKinds = NUMBER_ARMOR_KINDS;
            goodKinds = 0;
            break;
        case RING:
            totalKinds = NUMBER_RING_KINDS;
            goodKinds = NUMBER_RING_KINDS;
            break;
        case CHARM:
            totalKinds = gameConst->numberCharmKinds;
            goodKinds = gameConst->numberCharmKinds;
            break;
        default:
            totalKinds = 0;
            goodKinds = 0;
            break;
    }

    switch (polarityConstraint) {
        case MAGIC_POLARITY_MALEVOLENT:
            if (goodKinds == 0) {
                kindCount = 0;
            } else {
                kindCount = totalKinds - goodKinds;
            }
            break;
        case MAGIC_POLARITY_BENEVOLENT:
            kindCount = goodKinds;
            break;
        default:
            kindCount = totalKinds;
            break;
    }
    return kindCount;
}

// Gets the final unidentified item kind for the given category and magic polarity, if possible. Returns -1 if
// the final item kind cannot be determined.
static int tryGetLastUnidentifiedItemKind(enum itemCategory category, int polarityConstraint) {
    int lastItemKind = -1;
    int totalItemKinds = itemKindCount(category, 0);
    itemTable *theItemTable = tableForItemCategory(category);

    if (theItemTable && (totalItemKinds > 0)) {
        for (int i = 0; i < totalItemKinds; i++) {
            if (!(theItemTable[i].identified)
                && (theItemTable[i].magicPolarity == polarityConstraint || polarityConstraint == MAGIC_POLARITY_ANY)) {
                if (lastItemKind != -1) {
                    return -1; // At least two unidentified items remain.
                }
                lastItemKind = i;
            }
        }
    }
    return lastItemKind;
}

// Counts the number of items where the magic polarity has been revealed for the given item category
// and magic polarity.
static int magicPolarityRevealedItemKindCount(enum itemCategory category, int polarityConstraint) {
    int kindCount = -1;
    int totalItemKinds = itemKindCount(category, 0);
    itemTable *theItemTable = tableForItemCategory(category);

    if (theItemTable && (totalItemKinds > 0) && polarityConstraint) {
        kindCount = 0;
        for (int i = 0; i < totalItemKinds; i++) {
            if (theItemTable[i].magicPolarity == polarityConstraint &&
                    (theItemTable[i].identified || theItemTable[i].magicPolarityRevealed)) {
                kindCount += 1;
            }
        }
    }
    return kindCount;
}

// Try to identify the last item kind in a given category.
// The category must be in HAS_INTRINSIC_POLARITY.
// polarityConstraint is either 0 (ignore polarity) or +1/-1.
//
// We can identify the last unidentified item kind...
// 1. Of a category
// 2. Of a given polarity within a category if either...
//  A. Its polarity is known
//  B. All items of the opposite polarity are either identified or their polarity is known
static void tryIdentifyLastItemKind(enum itemCategory category, int polarityConstraint) {
    itemTable *theItemTable = tableForItemCategory(category);
    int lastItemKind = tryGetLastUnidentifiedItemKind(category, polarityConstraint);
    int oppositeCount, oppositeRevealedCount;

    if (lastItemKind >= 0) {

        if (polarityConstraint == MAGIC_POLARITY_ANY) {
            theItemTable[lastItemKind].identified = true;
        } else {
            int oppositeMagicPolarity = polarityConstraint * -1;
            oppositeRevealedCount = magicPolarityRevealedItemKindCount(category, oppositeMagicPolarity);
            oppositeCount = itemKindCount(category, oppositeMagicPolarity);
            if (theItemTable[lastItemKind].magicPolarityRevealed || oppositeRevealedCount == oppositeCount) {
                theItemTable[lastItemKind].identified = true;
            }
        }
    }
}

// Try to identify the last item of the given category or all categories. This function
// operates on flavored categories only. The base type of non-flavored categories are
// already identified (e.g. weapons, armor, charms, etc.)
static void tryIdentifyLastItemKinds(enum itemCategory category) {
    enum itemCategory loopCategory;
    int categoryCount = 1;

    if (category == HAS_INTRINSIC_POLARITY) {
        categoryCount = NUMBER_ITEM_CATEGORIES;
    }

    for (int i=0; i<categoryCount; i++) {
        loopCategory = categoryCount == 1 ? category : Fl(i);
        if (category & HAS_INTRINSIC_POLARITY & loopCategory) {
            tryIdentifyLastItemKind(loopCategory, MAGIC_POLARITY_BENEVOLENT);
            tryIdentifyLastItemKind(loopCategory, MAGIC_POLARITY_MALEVOLENT);
        }
    }
}

void identifyItemKind(item *theItem) {
    itemTable *theTable;
    short tableCount;

    theTable = tableForItemCategory(theItem->category);
    if (theTable) {
        theItem->flags &= ~ITEM_KIND_AUTO_ID;

        tableCount = 0;

        switch (theItem->category) {
            case SCROLL:
                tableCount = gameConst->numberScrollKinds;
                break;
            case POTION:
                tableCount = gameConst->numberPotionKinds;
                break;
            case WAND:
                tableCount = gameConst->numberWandKinds;
                break;
            case STAFF:
                tableCount = NUMBER_STAFF_KINDS;
                break;
            case RING:
                tableCount = NUMBER_RING_KINDS;
                break;
            default:
                break;
        }
        if ((theItem->category & RING)
            && theItem->enchant1 <= 0) {

            theItem->flags |= ITEM_IDENTIFIED;
        }

        if ((theItem->category & WAND)
            && theTable[theItem->kind].range.lowerBound == theTable[theItem->kind].range.upperBound) {

            theItem->flags |= ITEM_IDENTIFIED;
        }
        if (tableCount) {
            theTable[theItem->kind].identified = true;
            tryIdentifyLastItemKinds(theItem->category);
        }
    }
}

void autoIdentify(item *theItem) {
    short quantityBackup;
    char buf[COLS * 3], oldName[COLS * 3], newName[COLS * 3];

    if (tableForItemCategory(theItem->category)
        && !tableForItemCategory(theItem->category)[theItem->kind].identified) {

        identifyItemKind(theItem);
        quantityBackup = theItem->quantity;
        theItem->quantity = 1;
        itemName(theItem, newName, false, true, NULL);
        theItem->quantity = quantityBackup;
        if (theItem->category & (POTION | SCROLL)) {
            sprintf(buf, "(Значит, это был%s %s.)", itemGender(theItem) == RU_FEM ? "а" : itemGender(theItem) == RU_NEUT ? "о" : "", newName);
        } else {
            sprintf(buf, "(Значит, это %s.)", newName);
        }
        messageWithColor(buf, &itemMessageColor, 0);
    }

    if ((theItem->category & (WEAPON | ARMOR))
        && (theItem->flags & ITEM_RUNIC)
        && !(theItem->flags & ITEM_RUNIC_IDENTIFIED)) {

        itemName(theItem, oldName, false, false, NULL);
        theItem->flags |= (ITEM_RUNIC_IDENTIFIED | ITEM_RUNIC_HINTED);
        itemName(theItem, newName, true, true, NULL);
        sprintf(buf, "(Значит, %s %s - это %s.)", itemYour(theItem, RU_NOM), oldName, newName);
        messageWithColor(buf, &itemMessageColor, 0);
    }
}

// returns whether the item disappeared
static boolean hitMonsterWithProjectileWeapon(creature *thrower, creature *monst, item *theItem) {
    char buf[DCOLS * 2], theItemName[DCOLS], targetName[DCOLS], targetGen[DCOLS], armorRunicString[DCOLS];
    boolean thrownWeaponHit;
    item *equippedWeapon;
    short damage;

    if (!(theItem->category & WEAPON)) {
        return false;
    }
    // Check paladin feat before creatureState is changed
    if (thrower == &player && !(monst->info.flags & (MONST_IMMUNE_TO_WEAPONS))) {
        handlePaladinFeat(monst);
    }
    armorRunicString[0] = '\0';

    itemName(theItem, theItemName, false, false, NULL);
    monsterName(targetName, monst, true, RU_ACC);
    monsterName(targetGen, monst, true, RU_GEN);

    monst->status[STATUS_ENTRANCED] = 0;

    if (monst != &player
        && monst->creatureMode != MODE_PERM_FLEEING
        && monst->creatureState != MONSTER_FLEEING
        && !(monst->bookkeepingFlags & MB_CAPTIVE)
        && monst->creatureState != MONSTER_ALLY) {

        monst->creatureState = MONSTER_TRACKING_SCENT;
    }

    if (thrower == &player) {
        equippedWeapon = rogue.weapon;
        equipItem(theItem, true, NULL);
        thrownWeaponHit = attackHit(&player, monst);
        if (equippedWeapon) {
            equipItem(equippedWeapon, true, NULL);
        } else {
            unequipItem(theItem, true);
        }
    } else {
        thrownWeaponHit = attackHit(thrower, monst);
    }

    if (thrownWeaponHit) {
        damage = monst->info.flags & (MONST_IMMUNE_TO_WEAPONS | MONST_INVULNERABLE) ? 0 :
                  (randClump(theItem->damage) * damageFraction(netEnchant(theItem)) / FP_FACTOR);

        if (monst == &player) {
            applyArmorRunicEffect(armorRunicString, thrower, &damage, false);
        }

        if (inflictDamage(thrower, monst, damage, &red, false)) { // monster killed
            sprintf(buf, "%s %s %s.",
                    theItemName,
                    (monst->info.flags & MONST_INANIMATE) ? "уничтожает" : "убивает",
                    targetName);
            messageWithColor(buf, messageColorFromVictim(monst), 0);
            killCreature(monst, false);
        } else {
            sprintf(buf, "%s попадает в %s.", theItemName, targetName);
            if (theItem->flags & ITEM_RUNIC) {
                magicWeaponHit(monst, theItem, false);
            }
            messageWithColor(buf, messageColorFromVictim(monst), 0);
        }
        moralAttack(thrower, monst);
        splitMonster(monst, thrower);
        if (armorRunicString[0]) {
            message(armorRunicString, 0);
        }
        return true;
    } else {
        theItem->flags &= ~ITEM_PLAYER_AVOIDS; // Don't avoid thrown weapons that missed.
        sprintf(buf, "%s пролетает мимо %s.", theItemName, targetGen);
        message(buf, 0);
        return false;
    }
}

static void throwItem(item *theItem, creature *thrower, pos targetLoc, short maxDistance) {
    short i, numCells;
    creature *monst = NULL;
    char buf[COLS*3], buf2[COLS*3], buf3[COLS*3];
    enum displayGlyph displayChar;
    color foreColor, backColor, multColor;
    boolean hitSomethingSolid = false, fastForward = false;
    enum dungeonLayers layer;

    theItem->flags |= ITEM_PLAYER_AVOIDS; // Avoid thrown items, unless it's a weapon that misses a monster.

    pos originLoc = thrower->loc;
    short x = originLoc.x;
    short y = originLoc.y;

    // Using BOLT_NONE for throws because all flags are off, which means we'll try to avoid all obstacles in front of the target
    pos listOfCoordinates[MAX_BOLT_LENGTH];
    numCells = getLineCoordinates(listOfCoordinates, originLoc, targetLoc, &boltCatalog[BOLT_NONE]);

    thrower->ticksUntilTurn = thrower->attackSpeed;

    if (thrower != &player
        && (pmapAt(originLoc)->flags & IN_FIELD_OF_VIEW)) {

        monsterName(buf2, thrower, true, RU_NOM);
        itemNameCase(theItem, buf3, false, true, NULL, RU_ACC);
        sprintf(buf, "%s бросает %s.", buf2, buf3);
        message(buf, 0);
    }

    for (i=0; i<numCells && i < maxDistance; i++) {
        x = listOfCoordinates[i].x;
        y = listOfCoordinates[i].y;

        if (pmap[x][y].flags & (HAS_MONSTER | HAS_PLAYER)) {
            monst = monsterAtLoc((pos){ x, y });
            if (!(monst->bookkeepingFlags & MB_SUBMERGED)) {
//          if (projectileReflects(thrower, monst) && i < DCOLS*2) {
//              if (projectileReflects(thrower, monst)) { // if it scores another reflection roll, reflect at caster
//                  numCells = reflectBolt(originLoc[0], originLoc.y, listOfCoordinates, i, true);
//              } else {
//                  numCells = reflectBolt(-1, -1, listOfCoordinates, i, false); // otherwise reflect randomly
//              }
//
//              monsterName(buf2, monst, true, RU_NOM);
//              itemName(theItem, buf3, false, false, NULL);
//              sprintf(buf, "%s deflect%s the %s", buf2, (monst == &player ? "" : "s"), buf3);
//              combatMessage(buf, 0);
//              continue;
//          }
                if ((theItem->category & WEAPON)
                    && theItem->kind != INCENDIARY_DART
                    && hitMonsterWithProjectileWeapon(thrower, monst, theItem)) {
                    deleteItem(theItem);
                    return;
                }
                break;
            }
        }

        // We hit something!
        if (cellHasTerrainFlag((pos){ x, y }, (T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION))) {
            if ((theItem->category & WEAPON)
                && (theItem->kind == INCENDIARY_DART)
                && (cellHasTerrainFlag((pos){ x, y }, T_IS_FLAMMABLE) || (pmap[x][y].flags & (HAS_MONSTER | HAS_PLAYER)))) {
                // Incendiary darts thrown at flammable obstructions (foliage, wooden barricades, doors) will hit the obstruction
                // instead of bursting a cell earlier.
            } else if (cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_PASSABILITY)
                       && cellHasTMFlag((pos){ x, y }, TM_PROMOTES_ON_PLAYER_ENTRY)
                       && tileCatalog[pmap[x][y].layers[layerWithTMFlag(x, y, TM_PROMOTES_ON_PLAYER_ENTRY)]].flags & T_OBSTRUCTS_PASSABILITY) {
                layer = layerWithTMFlag(x, y, TM_PROMOTES_ON_PLAYER_ENTRY);
                if (tileCatalog[pmap[x][y].layers[layer]].flags & T_OBSTRUCTS_PASSABILITY) {
                    message(tileCatalog[pmap[x][y].layers[layer]].flavorText, 0);
                    promoteTile(x, y, layer, false);
                }
            } else {
                i--;
                if (i >= 0) {
                    x = listOfCoordinates[i].x;
                    y = listOfCoordinates[i].y;
                } else { // it was aimed point-blank into an obstruction
                    x = thrower->loc.x;
                    y = thrower->loc.y;
                }
            }
            hitSomethingSolid = true;
            break;
        }

        if (playerCanSee(x, y)) { // show the graphic
            getCellAppearance((pos){ x, y }, &displayChar, &foreColor, &backColor);
            foreColor = *(theItem->foreColor);
            if (playerCanDirectlySee(x, y)) {
                colorMultiplierFromDungeonLight(x, y, &multColor);
                applyColorMultiplier(&foreColor, &multColor);
            } else { // clairvoyant visible
                applyColorMultiplier(&foreColor, &clairvoyanceColor);
            }
            plotCharWithColor(theItem->displayChar, mapToWindow((pos){ x, y }), &foreColor, &backColor);

            if (!fastForward) {
                fastForward = rogue.playbackFastForward || pauseAnimation(25, PAUSE_BEHAVIOR_DEFAULT);
            }

            refreshDungeonCell((pos){ x, y });
        }

        if (x == targetLoc.x && y == targetLoc.y) { // reached its target
            break;
        }
    }

    if ((theItem->category & POTION) && (hitSomethingSolid || !cellHasTerrainFlag((pos){ x, y }, T_AUTO_DESCENT))) {
        if (theItem->kind == POTION_CONFUSION || theItem->kind == POTION_POISON
            || theItem->kind == POTION_PARALYSIS || theItem->kind == POTION_INCINERATION
            || theItem->kind == POTION_DARKNESS || theItem->kind == POTION_LICHEN
            || theItem->kind == POTION_DESCENT) {
            switch (theItem->kind) {
                case POTION_POISON:
                    strcpy(buf, "колба разбивается, и из неё вырывается смертоносное пурпурное облако!");
                    spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_POISON_GAS_CLOUD_POTION], true, false);
                    message(buf, 0);
                    break;
                case POTION_CONFUSION:
                    strcpy(buf, "колба разбивается, и из неё вырывается разноцветное облако!");
                    spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_CONFUSION_GAS_CLOUD_POTION], true, false);
                    message(buf, 0);
                    break;
                case POTION_PARALYSIS:
                    strcpy(buf, "колба разбивается, и из неё вырывается облако розового газа!");
                    spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_PARALYSIS_GAS_CLOUD_POTION], true, false);
                    message(buf, 0);
                    break;
                case POTION_INCINERATION:
                    strcpy(buf, "колба разбивается, и её содержимое яростно вспыхивает!");
                    message(buf, 0);
                    spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_INCINERATION_POTION], true, false);
                    break;
                case POTION_DARKNESS:
                    strcpy(buf, "колба разбивается, и свет вокруг начинает меркнуть.");
                    spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_DARKNESS_POTION], true, false);
                    message(buf, 0);
                    break;
                case POTION_DESCENT:
                    strcpy(buf, "колба разбивается, и земля исчезает!");
                    message(buf, 0);
                    spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_HOLE_POTION], true, false);
                    break;
                case POTION_LICHEN:
                    strcpy(buf, "колба разбивается, и из неё высыпаются смертоносные споры!");
                    message(buf, 0);
                    spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_LICHEN_PLANTED], true, false);
                    break;
            }

            autoIdentify(theItem);

            refreshDungeonCell((pos){ x, y });

            //if (pmap[x][y].flags & (HAS_MONSTER | HAS_PLAYER)) {
            //  monst = monsterAtLoc((pos){ x, y });
            //  applyInstantTileEffectsToCreature(monst);
            //}
        } else {
            ruForms liquidForms;
            char where[COLS * 2];
            ruCountForms(1, false, RU_NOM, &liquidForms);
            ruPhrase(buf2, "", potionTable[theItem->kind].flavor, "", "жидкость", &liquidForms);
            tileLocative(where, x, y, true);
            sprintf(buf, "колба разбивается, и %s безвредно растекается %s.", buf2, where);
            message(buf, 0);
            // hallucination is the only malevolent potion that splashes harmlessly when thrown
            if (theItem->kind == POTION_HALLUCINATION) {
                if (theItem->flags & ITEM_MAGIC_DETECTED
                    || (magicPolarityRevealedItemKindCount(theItem->category, 1) == gameConst->numberGoodPotionKinds)) {
                    autoIdentify(theItem);
                }
            }
        }
        deleteItem(theItem);
        return; // potions disappear when they break
    }
    if ((theItem->category & WEAPON) && theItem->kind == INCENDIARY_DART) {
        spawnDungeonFeature(x, y, &dungeonFeatureCatalog[DF_DART_EXPLOSION], true, false);
        if (pmap[x][y].flags & (HAS_MONSTER | HAS_PLAYER)) {
            exposeCreatureToFire(monsterAtLoc((pos){ x, y }));
        }
        deleteItem(theItem);
        return;
    }
    pos dropLoc;
    getQualifyingLocNear(&dropLoc, (pos){ x, y }, true, 0, (T_OBSTRUCTS_ITEMS | T_OBSTRUCTS_PASSABILITY), (HAS_ITEM), false, false);
    placeItemAt(theItem, dropLoc);
    refreshDungeonCell(dropLoc);
}

/*
Called when the player chooses to throw an item. theItem is optional; if it is
NULL, the player is prompted to choose one. If autoThrow is true and the last
targeted creature is still targetable, the item is thrown at it without prompting.
*/
void throwCommand(item *theItem, boolean autoThrow) {
    item *thrownItem;
    char buf[COLS * 2], theName[COLS], buf2[COLS];
    unsigned char command[10];
    short maxDistance, quantity;

    command[0] = THROW_KEY;

    //
    // From inventory, we know item
    // Else ask ITEM
    //
    if (theItem == NULL) {
        theItem = promptForItemOfType((ALL_ITEMS), 0, 0,
                                      KEYBOARD_LABELS ? "Бросить что? (a-z, shift - подробнее; <esc> - отмена)" : "Бросить что?", true);
    }
    if (theItem == NULL) {
        return;
    }

    //
    // Change quantity to 1 to generate name of item ("a" and not "some, the, etc")
    //
    quantity = theItem->quantity;
    theItem->quantity = 1;
    itemName(theItem, theName, false, false, NULL);
    theItem->quantity = quantity;

    command[1] = theItem->inventoryLetter;
    confirmMessages();

    //
    // If special item (not throw item)
    // -> Confirm before throw
    if (((theItem->flags & ITEM_EQUIPPED) || theItem->timesEnchanted > 0)
        && theItem->quantity <= 1) {

        itemNameCase(theItem, buf2, false, false, NULL, RU_ACC);
        sprintf(buf, "Ты точно хочешь бросить %s %s?", itemOwn(theItem, RU_ACC), buf2);
        if (!confirm(buf, false)) {
            return;
        }
        if (theItem->flags & ITEM_CURSED) {
            sprintf(buf, "Ты не можешь снять %s %s: похоже, %s проклят%s.", itemOwn(theItem, RU_ACC), buf2,
                    itemEnding(theItem, "он", "она", "оно", "они"), itemEnding(theItem, "", "а", "о", "ы"));
            messageWithColor(buf, &itemMessageColor, 0);
            return;
        }
    }

    //
    // Ask location to throw
    //
    item oneItem = *theItem;
    oneItem.quantity = 1;
    itemNameCase(&oneItem, buf2, false, false, NULL, RU_ACC);
    sprintf(buf, "Куда бросить %s%s%s? (<hjklyubn>, мышь или <tab>)",
            (theItem->quantity > 1 ? "" : itemOwn(theItem, RU_ACC)),
            (theItem->quantity > 1 ? "" : " "),
            buf2);
    temporaryMessage(buf, REFRESH_SIDEBAR);
    maxDistance = (12 + 2 * max(rogue.strength - player.weaknessAmount - 12, 2));

    pos zapTarget;
    if (autoThrow && canAutoTargetMonster(rogue.lastTarget, theItem, AUTOTARGET_MODE_THROW)) {
        zapTarget = rogue.lastTarget->loc;
    } else if (!chooseTarget(&zapTarget, maxDistance, AUTOTARGET_MODE_THROW, theItem)) {
        // player doesn't choose a target? return
        return;
    }

    if ((theItem->flags & ITEM_EQUIPPED) && theItem->quantity <= 1) {
        unequipItem(theItem, false);
    }
    command[2] = '\0';
    recordKeystrokeSequence(command);
    recordMouseClick(mapToWindowX(zapTarget.x), mapToWindowY(zapTarget.y), true, false);

    confirmMessages();

    thrownItem = generateItem(ALL_ITEMS, -1);   // generate item object in memory
    *thrownItem = *theItem;                     // clone the item
    thrownItem->flags &= ~ITEM_EQUIPPED;        // item not equiped
    thrownItem->quantity = 1;                   // item thrown, so quantity == 1

    itemName(thrownItem, theName, false, false, NULL); // update name of the thrown item

    throwItem(thrownItem, &player, zapTarget, maxDistance);

    // Update inventory
    // -> Now decrement or delete the thrown item out of the inventory.
    // -> Save last item thrown
    if (theItem->quantity > 1) {
        theItem->quantity--;
        rogue.lastItemThrown = theItem;
    } else {
        rogue.lastItemThrown = NULL;
        if (rogue.swappedIn == theItem || rogue.swappedOut == theItem) {
            rogue.swappedIn = NULL;
            rogue.swappedOut = NULL;
        }
        removeItemFromChain(theItem, packItems);
        deleteItem(theItem);
    }
    playerTurnEnded();
}

void relabel(item *theItem) {
    item *oldItem;
    char buf[COLS * 3], theName[COLS], newLabel;
    unsigned char command[10];

    if (!KEYBOARD_LABELS && !rogue.playbackMode) {
        return;
    }
    if (theItem == NULL) {
        theItem = promptForItemOfType((ALL_ITEMS), 0, 0,
                                      KEYBOARD_LABELS ? "Сменить букву чего? (a-z, shift - подробнее; <esc> - отмена)" : "Сменить букву чего?", true);
    }
    if (theItem == NULL) {
        return;
    }
    temporaryMessage("Новая буква? (a-z)", 0);
    newLabel = '\0';
    do {
        newLabel = nextKeyPress(true);
    } while (!newLabel);

    if (newLabel >= 'A' && newLabel <= 'Z') {
        newLabel += 'a' - 'A'; // lower-case.
    }
    if (newLabel >= 'a' && newLabel <= 'z') {
        if (newLabel != theItem->inventoryLetter) {
            command[0] = RELABEL_KEY;
            command[1] = theItem->inventoryLetter;
            command[2] = newLabel;
            command[3] = '\0';
            recordKeystrokeSequence(command);

            oldItem = itemOfPackLetter(newLabel);
            if (oldItem) {
                oldItem->inventoryLetter = theItem->inventoryLetter;
                itemName(oldItem, theName, true, true, NULL);
                sprintf(buf, "%s теперь под буквой (%c);", theName, oldItem->inventoryLetter);
                messageWithColor(buf, &itemMessageColor, 0);
            }
            theItem->inventoryLetter = newLabel;
            itemName(theItem, theName, true, true, NULL);
            sprintf(buf, "%s%s теперь под буквой (%c).", oldItem ? " " : "", theName, newLabel);
            messageWithColor(buf, &itemMessageColor, 0);
        } else {
            itemName(theItem, theName, true, true, NULL);
            sprintf(buf, "%s и так под буквой (%c).",
                    theName,
                    theItem->inventoryLetter);
            messageWithColor(buf, &itemMessageColor, 0);
        }
    }
}

// If the most recently equipped item caused another item to be unequiped, is
// uncursed, and both haven't left the inventory since, swap them back.
void swapLastEquipment(void) {
    item *theItem;
    unsigned char command[10];

    if (rogue.swappedIn == NULL || rogue.swappedOut == NULL) {
        confirmMessages();
        message("Тебе нечего менять.", 0);
        return;
    }

    if (!equipItem(rogue.swappedOut, false, rogue.swappedIn)) {
        // Cursed
        return;
    }

    command[0] = SWAP_KEY;
    command[1] = '\0';
    recordKeystrokeSequence(command);

    theItem = rogue.swappedIn;
    rogue.swappedIn = rogue.swappedOut;
    rogue.swappedOut = theItem;

    playerTurnEnded();
}

// If the blink trajectory lands in lava based on the player's knowledge, abort.
// If the blink trajectory might land in lava based on the player's knowledge,
// prompt for confirmation.
static boolean playerCancelsBlinking(const pos originLoc, const pos targetLoc, const short maxDistance) {
    short numCells, i, x, y;
    boolean certainDeath = false;
    boolean possibleDeath = false;
    unsigned long tFlags, tmFlags;

    if (rogue.playbackMode) {
        return false;
    }

    if (player.status[STATUS_IMMUNE_TO_FIRE]
        || player.status[STATUS_LEVITATING]) {
        return false;
    }

    pos impactLoc;
    getImpactLoc(&impactLoc, originLoc, targetLoc, maxDistance > 0 ? maxDistance : DCOLS, true, &boltCatalog[BOLT_BLINKING]);
    getLocationFlags(impactLoc.x, impactLoc.y, &tFlags, &tmFlags, NULL, true);
    if (maxDistance > 0) {
        if ((pmapAt(impactLoc)->flags & DISCOVERED)
            && (tFlags & T_LAVA_INSTA_DEATH)
            && !(tFlags & (T_ENTANGLES | T_AUTO_DESCENT))
            && !(tmFlags & TM_EXTINGUISHES_FIRE)) {

            certainDeath = possibleDeath = true;
        }
    } else {
        certainDeath = true;
        pos coordinates[DCOLS];
        numCells = getLineCoordinates(coordinates, originLoc, targetLoc, &boltCatalog[BOLT_BLINKING]);
        for (i = 0; i < numCells; i++) {
            x = coordinates[i].x;
            y = coordinates[i].y;
            if (pmap[x][y].flags & DISCOVERED) {
                getLocationFlags(x, y, &tFlags, &tmFlags, NULL, true);
                if ((tFlags & T_LAVA_INSTA_DEATH)
                    && !(tFlags & (T_ENTANGLES | T_AUTO_DESCENT))
                    && !(tmFlags & TM_EXTINGUISHES_FIRE)) {

                    possibleDeath = true;
                } else if (i >= staffBlinkDistance(2 * FP_FACTOR) - 1) {
                    // Found at least one possible safe landing spot.
                    certainDeath = false;
                }
            }
            if (x == impactLoc.x && y == impactLoc.y) {
                break;
            }
        }
    }
    if (possibleDeath && certainDeath) {
        message("это верная смерть!", 0);
        return true;
    }
    if (possibleDeath
        && !confirm("Прыгнуть через лаву, не зная дальности?", false)) {
        return true;
    }
    return false;
}

/// @brief Records the keystroke sequence when a player applies an item
/// @param theItem the item that was used
static void recordApplyItemCommand(item *theItem) {
    if (!theItem) {
        return;
    }

    unsigned char command[3] = {'\0'};

    command[0] = APPLY_KEY;
    command[1] = theItem->inventoryLetter;
    recordKeystrokeSequence(command);
}

static boolean useStaffOrWand(item *theItem) {
    char buf[COLS], buf2[COLS], buf3[COLS];
    short maxDistance;
    boolean autoID, confirmedTarget;
    bolt theBolt;

    if (theItem->charges <= 0 && (theItem->flags & ITEM_IDENTIFIED)) {
        itemNameCase(theItem, buf2, false, false, NULL, RU_GEN);
        sprintf(buf, "У %s %s не осталось зарядов.", itemYour(theItem, RU_GEN), buf2);
        messageWithColor(buf, &itemMessageColor, 0);
        return false;
    }
    temporaryMessage("Куда? (<hjklyubn>, мышь или <tab>; <return> - подтвердить)", REFRESH_SIDEBAR);
    itemNameCase(theItem, buf2, false, false, NULL, RU_ACC);
    sprintf(buf, "Ты применяешь %s %s:", itemYour(theItem, RU_ACC), buf2);
    printString(buf, mapToWindowX(0), 1, &itemMessageColor, &black, NULL);

    theBolt = boltCatalog[tableForItemCategory(theItem->category)[theItem->kind].power];
    if (theItem->category == STAFF) {
        theBolt.magnitude = theItem->enchant1;
    }

    if ((theItem->category & STAFF) && theItem->kind == STAFF_BLINKING
        && theItem->flags & (ITEM_IDENTIFIED | ITEM_MAX_CHARGES_KNOWN)) {

        maxDistance = staffBlinkDistance(netEnchant(theItem));
    } else {
        maxDistance = -1;
    }

    boolean boltKnown = tableForItemCategory(theItem->category)[theItem->kind].identified;
    pos originLoc = player.loc;
    pos zapTarget;
    confirmedTarget = chooseTarget(&zapTarget, maxDistance, AUTOTARGET_MODE_USE_STAFF_OR_WAND, theItem);
    if (confirmedTarget
        && boltKnown
        && theBolt.boltEffect == BE_BLINKING
        && playerCancelsBlinking(originLoc, zapTarget, maxDistance)) {

        confirmedTarget = false;
    }

    if (confirmedTarget) {

        recordApplyItemCommand(theItem);
        recordMouseClick(mapToWindowX(zapTarget.x), mapToWindowY(zapTarget.y), true, false);
        confirmMessages();

        rogue.featRecord[FEAT_PURE_WARRIOR] = false;

        if (theItem->charges > 0) {

            creature *monst = monsterAtLoc(zapTarget);
            if (monst) {
                monsterName(buf3, monst, true, RU_NOM);
                monsterName(buf3, monst, true, RU_ACC);
                itemNameCase(theItem, buf2, false, false, NULL, RU_ACC);
                sprintf(buf, "ты направляешь %s %s на %s.", itemOwn(theItem, RU_ACC), buf2, buf3);
                itemName(theItem, buf2, false, false, NULL);
            } else {
                itemNameCase(theItem, buf3, false, false, NULL, RU_INS);
                sprintf(buf, "ты взмахиваешь %s %s.", itemOwn(theItem, RU_INS), buf3);
            }
            message(buf, 0);

            autoID = zap(originLoc, zapTarget,
                         &theBolt,
                         !boltKnown);   // hide bolt details
            if (autoID) {
                if (!tableForItemCategory(theItem->category)[theItem->kind].identified) {
                    sprintf(buf, "(Значит, %s %s - это ", itemYour(theItem, RU_NOM), buf2);
                    identifyItemKind(theItem);
                    itemName(theItem, buf2, false, true, NULL);
                    strcat(buf, buf2);
                    strcat(buf, ".)");
                    messageWithColor(buf, &itemMessageColor, 0);
                }
            }
        } else {
            if (theItem->category == STAFF) {
                sprintf(buf, "%s %s шипит и гаснет: похоже, заряды пока кончились.", itemYour(theItem, RU_NOM), buf2);
            } else {
                sprintf(buf, "%s %s шипит и гаснет: похоже, заряды кончились.", itemYour(theItem, RU_NOM), buf2);
            }
            messageWithColor(buf, &itemMessageColor, 0);
            theItem->flags |= ITEM_MAX_CHARGES_KNOWN;
            playerTurnEnded();
            return false;
        }
    } else {
        return false;
    }

    if (theItem->category & STAFF) {
        theItem->lastUsed[2] = theItem->lastUsed[1];
        theItem->lastUsed[1] = theItem->lastUsed[0];
        theItem->lastUsed[0] = rogue.absoluteTurnNumber;
    }

    if (theItem->charges > 0) {
        theItem->charges--;
        if (theItem->category == WAND) {
            theItem->enchant2++; // keeps track of how many times the wand has been discharged for the player's convenience
        }
    }

    return true;
}

static void summonGuardian(item *theItem) {
    short x = player.loc.x, y = player.loc.y;
    creature *monst;

    monst = generateMonster(MK_CHARM_GUARDIAN, false, false);
    monst->loc = getQualifyingPathLocNear((pos){ x, y }, true,
                             T_DIVIDES_LEVEL & avoidedFlagsForMonster(&(monst->info)) & ~T_SPONTANEOUSLY_IGNITES, HAS_PLAYER,
                             avoidedFlagsForMonster(&(monst->info)) & ~T_SPONTANEOUSLY_IGNITES, (HAS_PLAYER | HAS_MONSTER | HAS_STAIRS), false);
    monst->bookkeepingFlags |= (MB_FOLLOWER | MB_BOUND_TO_LEADER | MB_DOES_NOT_TRACK_LEADER);
    monst->bookkeepingFlags &= ~MB_JUST_SUMMONED;
    monst->leader = &player;
    monst->creatureState = MONSTER_ALLY;
    monst->ticksUntilTurn = monst->info.attackSpeed + 1; // So they don't move before the player's next turn.
    monst->status[STATUS_LIFESPAN_REMAINING] = monst->maxStatus[STATUS_LIFESPAN_REMAINING] = charmGuardianLifespan(netEnchant(theItem));
    pmapAt(monst->loc)->flags |= HAS_MONSTER;
    fadeInMonster(monst);
}

/// @brief Decrements item quantity or removes an item from inventory if it's the last one
/// @param theItem the item to consume
static void consumePackItem(item *theItem) {

    if (theItem->quantity > 1) {
        theItem->quantity--;
    } else {
        removeItemFromChain(theItem, packItems);
        deleteItem(theItem);
    }
}

/// @brief The player eats the given item, nutrition is increased, the item is removed from inventory, and the
/// action is optionally recorded. If the player isn't hungry enough they can cancel the action.
/// @param theItem the item to eat
/// @param recordCommand set to true if called from the apply command and we need to record the command sequence
/// @return true if the player ate the item
boolean eat(item *theItem, boolean recordCommands) {
    if (!(theItem->category & FOOD)) {
        return false;
    }

    if (STOMACH_SIZE - player.status[STATUS_NUTRITION] < foodTable[theItem->kind].power) { // Not hungry enough.
        char buf[COLS * 3];
        sprintf(buf, "Ты не так голоден, чтобы оценить %s по достоинству. Всё равно съесть?",
                (theItem->kind == RATION ? "паёк" : "манго"));
        if (!confirm(buf, false)) {
            return false;
        }
    }

    player.status[STATUS_NUTRITION] = min(foodTable[theItem->kind].power + player.status[STATUS_NUTRITION], STOMACH_SIZE);
    if (theItem->kind == RATION) {
        messageWithColor("Паёк оказался очень вкусным!", &itemMessageColor, 0);
    } else {
        messageWithColor("Ах, какое сочное манго!", &itemMessageColor, 0);
    }

    if (recordCommands) {
        recordApplyItemCommand(theItem);
    }

    consumePackItem(theItem);

    return true;
}

static boolean useCharm(item *theItem) {

    if (theItem->charges > 0) {
        char buf[COLS * 3], buf2[COLS * 3];
        itemName(theItem, buf2, false, false, NULL);
        sprintf(buf, "Твой %s ещё не перезарядился.", buf2);
        messageWithColor(buf, &itemMessageColor, 0);
        return false;
    }

    fixpt enchant = netEnchant(theItem);

    rogue.featRecord[FEAT_PURE_WARRIOR] = false;

    switch (theItem->kind) {
        case CHARM_HEALTH:
            heal(&player, charmHealing(enchant), false);
            message("Ты чувствуешь себя гораздо лучше.", 0);
            break;
        case CHARM_PROTECTION:
            if (charmProtection(enchant) > player.status[STATUS_SHIELDED]) {
                player.status[STATUS_SHIELDED] = charmProtection(enchant);
            }
            player.maxStatus[STATUS_SHIELDED] = player.status[STATUS_SHIELDED];
            if (boltCatalog[BOLT_SHIELDING].backColor) {
                flashMonster(&player, boltCatalog[BOLT_SHIELDING].backColor, 100);
            }
            message("Вокруг тебя сгущается мерцающий щит.", 0);
            break;
        case CHARM_HASTE:
            haste(&player, charmEffectDuration(theItem->kind, theItem->enchant1));
            break;
        case CHARM_FIRE_IMMUNITY:
            player.status[STATUS_IMMUNE_TO_FIRE] = player.maxStatus[STATUS_IMMUNE_TO_FIRE] = charmEffectDuration(theItem->kind, theItem->enchant1);
            if (player.status[STATUS_BURNING]) {
                extinguishFireOnCreature(&player);
            }
            message("ты больше не боишься огня.", 0);
            break;
        case CHARM_INVISIBILITY:
            imbueInvisibility(&player, charmEffectDuration(theItem->kind, theItem->enchant1));
            message("Ты вздрагиваешь: по спине пробегает холодок.", 0);
            break;
        case CHARM_TELEPATHY:
            makePlayerTelepathic(charmEffectDuration(theItem->kind, theItem->enchant1));
            break;
        case CHARM_LEVITATION:
            player.status[STATUS_LEVITATING] = player.maxStatus[STATUS_LEVITATING] = charmEffectDuration(theItem->kind, theItem->enchant1);
            player.bookkeepingFlags &= ~MB_SEIZED; // break free of holding monsters
            message("ты взмываешь в воздух!", 0);
            break;
        case CHARM_SHATTERING:
            messageWithColor("твой оберег испускает волну бирюзового света, пронзающую стены вокруг!", &itemMessageColor, 0);
            crystalize(charmShattering(enchant));
            break;
        case CHARM_GUARDIAN:
            messageWithColor("твой оберег вспыхивает, и из воздуха возникает мифический страж!", &itemMessageColor, 0);
            summonGuardian(theItem);
            break;
        case CHARM_TELEPORTATION:
            teleport(&player, INVALID_POS, true);
            break;
        case CHARM_RECHARGING:
            rechargeItems(STAFF);
            break;
        case CHARM_NEGATION:
            negationBlast("твой оберег", charmNegationRadius(enchant) + 1); // Add 1 because otherwise radius 1 would affect only the player.
            break;
        default:
            break;
    }

    theItem->charges = charmRechargeDelay(theItem->kind, theItem->enchant1);
    recordApplyItemCommand(theItem);
    return true;
}

void apply(item *theItem) {
    char buf[COLS * 3], buf2[COLS * 3];

    if (!theItem) {
        theItem = promptForItemOfType((SCROLL|FOOD|POTION|STAFF|WAND|CHARM), 0, 0,
                                      KEYBOARD_LABELS ? "Применить что? (a-z, shift - подробнее; <esc> - отмена)" : "Применить что?",
                                      true);
    }

    if (theItem == NULL) {
        return;
    }

    confirmMessages();
    switch (theItem->category) {
        case FOOD:
            if (eat(theItem, true)) {
                break;
            }
            return;
        case POTION:
            if (drinkPotion(theItem)) {
                break;
            }
            return;
        case SCROLL:
            if (readScroll(theItem)) {
                consumePackItem(theItem);
                break;
            }
            return;
        case STAFF:
        case WAND:
            if (useStaffOrWand(theItem)) {
                break;
            }
            return;
        case CHARM:
            if (useCharm(theItem)) {
                break;
            }
            return;
        default:
            itemNameCase(theItem, buf2, false, true, NULL, RU_ACC);
            sprintf(buf, "нельзя применить %s.", buf2);
            message(buf, 0);
            return;
    }

    playerTurnEnded();
}

void identify(item *theItem) {
    theItem->flags |= ITEM_IDENTIFIED;
    theItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
    if (theItem->flags & ITEM_RUNIC) {
        theItem->flags |= (ITEM_RUNIC_IDENTIFIED | ITEM_RUNIC_HINTED);
    }
    if (theItem->category & RING) {
        updateRingBonuses();
    }
    identifyItemKind(theItem);
}

static short lotteryDraw(short *frequencies, short itemCount) {
    short i, maxFreq, randIndex;
    maxFreq = 0;
    for (i = 0; i < itemCount; i++) {
        maxFreq += frequencies[i];
    }
    brogueAssert(maxFreq > 0);
    randIndex = rand_range(0, maxFreq - 1);
    for (i = 0; i < itemCount; i++) {
        if (frequencies[i] > randIndex) {
            return i;
        } else {
            randIndex -= frequencies[i];
        }
    }
    brogueAssert(false);
    return 0;
}

short chooseVorpalEnemy(void) {
    short i, frequencies[MONSTER_CLASS_COUNT];
    for (i = 0; i < MONSTER_CLASS_COUNT; i++) {
        if (monsterClassCatalog[i].maxDepth <= 0
            || rogue.depthLevel <= monsterClassCatalog[i].maxDepth) {

            frequencies[i] = monsterClassCatalog[i].frequency;
        } else {
            frequencies[i] = 0;
        }
    }
    return lotteryDraw(frequencies, MONSTER_CLASS_COUNT);
}

void describeMonsterClass(char *buf, const short classID, boolean conjunctionAnd, enum ruCase grammaticalCase) {
    short i;
    char buf2[50];

    buf[0] = '\0';
    for (i = 0; monsterClassCatalog[classID].memberList[i] != 0; i++) {
        ruDecline(buf2, monsterCatalog[monsterClassCatalog[classID].memberList[i]].monsterName, grammaticalCase);
        if (monsterClassCatalog[classID].memberList[i + 1] != 0) {
            if (monsterClassCatalog[classID].memberList[i + 2] == 0) {
                strcat(buf2, conjunctionAnd ? " и " : " или ");
            } else {
                strcat(buf2, ", ");
            }
        }
        strcat(buf, buf2);
    }
}

void updateIdentifiableItem(item *theItem) {
    if ((theItem->category & SCROLL) && scrollTable[theItem->kind].identified) {
        theItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
    } else if ((theItem->category & POTION) && potionTable[theItem->kind].identified) {
        theItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
    } else if ((theItem->category & (RING | STAFF | WAND))
               && (theItem->flags & ITEM_IDENTIFIED)
               && tableForItemCategory(theItem->category)[theItem->kind].identified) {

        theItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
    } else if ((theItem->category & (WEAPON | ARMOR))
               && (theItem->flags & ITEM_IDENTIFIED)
               && (!(theItem->flags & ITEM_RUNIC) || (theItem->flags & ITEM_RUNIC_IDENTIFIED))) {

        theItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
    } else if (theItem->category & NEVER_IDENTIFIABLE) {
        theItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
    }
}

void updateIdentifiableItems(void) {
    item *theItem;
    for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        updateIdentifiableItem(theItem);
    }
    for (theItem = floorItems; theItem != NULL; theItem = theItem->nextItem) {
        updateIdentifiableItem(theItem);
    }
}

static void magicMapCell(short x, short y) {
    pmap[x][y].flags |= MAGIC_MAPPED;
    pmap[x][y].rememberedTerrainFlags = tileCatalog[pmap[x][y].layers[DUNGEON]].flags | tileCatalog[pmap[x][y].layers[LIQUID]].flags;
    pmap[x][y].rememberedTMFlags = tileCatalog[pmap[x][y].layers[DUNGEON]].mechFlags | tileCatalog[pmap[x][y].layers[LIQUID]].mechFlags;
    if (pmap[x][y].layers[LIQUID] && tileCatalog[pmap[x][y].layers[LIQUID]].drawPriority < tileCatalog[pmap[x][y].layers[DUNGEON]].drawPriority) {
        pmap[x][y].rememberedTerrain = pmap[x][y].layers[LIQUID];
    } else {
        pmap[x][y].rememberedTerrain = pmap[x][y].layers[DUNGEON];
    }
}

static boolean uncurse( item *theItem ) {
    if (theItem->flags & ITEM_CURSED) {
        theItem->flags &= ~ITEM_CURSED;
        return true;
    }
    return false;
}

boolean readScroll(item *theItem) {
    short i, j, x, y, numberOfMonsters = 0;
    item *tempItem;
    creature *monst;
    boolean hadEffect = false;
    char buf[COLS * 3], buf2[COLS * 3];
    item *theScroll = theItem;

    itemTable scrollKind = tableForItemCategory(theItem->category)[theItem->kind];

    if (magicCharDiscoverySuffix(theItem->category, theItem->kind) == -1
        && ((theItem->flags & ITEM_MAGIC_DETECTED) || scrollKind.identified)) {

        if (scrollKind.identified) {
            sprintf(buf, "Точно прочитать свиток %s?", scrollKind.name);
        } else {
            sprintf(buf, "Точно прочитать проклятый свиток?");
        }
        if (!confirm(buf, false)) {
            return false;
        }
    }

    // Past the point of no return.
    recordApplyItemCommand(theItem);

    switch (theItem->kind) {
        case SCROLL_IDENTIFY:
            identify(theItem);
            updateIdentifiableItems();
            messageWithColor("это свиток опознания.", &itemMessageColor, REQUIRE_ACKNOWLEDGMENT);
            if (numberOfMatchingPackItems(ALL_ITEMS, ITEM_CAN_BE_IDENTIFIED, 0, false) == 0) {
                message("всё в твоём рюкзаке уже опознано.", 0);
                break; // regardless, the scroll is consumed
            }
            do {
                theItem = promptForItemOfType((ALL_ITEMS), ITEM_CAN_BE_IDENTIFIED, 0,
                                              KEYBOARD_LABELS ? "Опознать что? (a-z; shift - подробнее)" : "Опознать что?",
                                              false);
                if (rogue.gameHasEnded) {
                    return false;
                }
                if (theItem && !(theItem->flags & ITEM_CAN_BE_IDENTIFIED)) {
                    confirmMessages();
                    itemName(theItem, buf2, true, true, NULL);
                    sprintf(buf, "ты уже знаешь, что это %s.", buf2);
                    messageWithColor(buf, &itemMessageColor, 0);
                }
            } while (theItem == NULL || !(theItem->flags & ITEM_CAN_BE_IDENTIFIED));
            recordKeystroke(theItem->inventoryLetter, false, false);
            confirmMessages();
            identify(theItem);
            itemName(theItem, buf, true, true, NULL);
            sprintf(buf2, "это %s.", buf);
            messageWithColor(buf2, &itemMessageColor, 0);
            break;
        case SCROLL_TELEPORT:
            teleport(&player, INVALID_POS, true);
            break;
        case SCROLL_REMOVE_CURSE:
            for (tempItem = packItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
                hadEffect |= uncurse(tempItem);
            }
            if (hadEffect) {
                message("твой рюкзак озаряется очищающим светом, и злая сила рассеивается.", 0);
            } else {
                message("твой рюкзак озаряется очищающим светом, но ничего не происходит.", 0);
            }
            break;
        case SCROLL_ENCHANTING:
            identify(theItem);
            messageWithColor("это свиток зачарования.", &itemMessageColor, REQUIRE_ACKNOWLEDGMENT);
            if (!numberOfMatchingPackItems((WEAPON | ARMOR | RING | STAFF | WAND | CHARM), 0, 0, false)) {
                confirmMessages();
                message("у тебя нет ничего, что можно зачаровать.", 0);
                break; // regardless, the scroll is consumed
            }
            do {
                theItem = promptForItemOfType((WEAPON | ARMOR | RING | STAFF | WAND | CHARM), 0, 0,
                                              KEYBOARD_LABELS ? "Зачаровать что? (a-z; shift - подробнее)" : "Зачаровать что?",
                                              false);
                confirmMessages();
                if (theItem == NULL || !(theItem->category & (WEAPON | ARMOR | RING | STAFF | WAND | CHARM))) {
                    message("Это нельзя зачаровать.", REQUIRE_ACKNOWLEDGMENT);
                }
                if (rogue.gameHasEnded) {
                    return false;
                }
            } while (theItem == NULL || !(theItem->category & (WEAPON | ARMOR | RING | STAFF | WAND | CHARM)));
            recordKeystroke(theItem->inventoryLetter, false, false);
            confirmMessages();

            theItem->timesEnchanted += enchantMagnitude();
            switch (theItem->category) {
                case WEAPON:
                    theItem->strengthRequired = max(0, theItem->strengthRequired - enchantMagnitude());
                    theItem->enchant1 += enchantMagnitude();
                    if (theItem->quiverNumber) {
                        theItem->quiverNumber = rand_range(1, 60000);
                    }
                    break;
                case ARMOR:
                    theItem->strengthRequired = max(0, theItem->strengthRequired - enchantMagnitude());
                    theItem->enchant1 += enchantMagnitude();
                    break;
                case RING:
                    theItem->enchant1 += enchantMagnitude();
                    updateRingBonuses();
                    if (theItem->kind == RING_CLAIRVOYANCE) {
                        updateClairvoyance();
                        displayLevel();
                    }
                    break;
                case STAFF:
                    theItem->enchant1 += enchantMagnitude();
                    theItem->charges += enchantMagnitude();
                    theItem->enchant2 = 500 / theItem->enchant1;
                    break;
                case WAND:
                    theItem->charges += wandTable[theItem->kind].range.lowerBound * enchantMagnitude();
                    break;
                case CHARM:
                    theItem->enchant1 += enchantMagnitude();
                    theItem->charges = min(0, theItem->charges); // Enchanting instantly recharges charms.
                    break;
                default:
                    break;
            }
            if ((theItem->category & (WEAPON | ARMOR | STAFF | RING | CHARM))
                && theItem->enchant1 >= 16) {

                rogue.featRecord[FEAT_SPECIALIST] = true;
            }
            if (theItem->flags & ITEM_EQUIPPED) {
                equipItem(theItem, true, NULL);
            }
            itemName(theItem, buf, false, false, NULL);
            sprintf(buf2, "%s %s на миг вспыхива%s во тьме.", itemYour(theItem, RU_NOM), buf,
                    itemEnding(theItem, "ет", "ет", "ет", "ют"));
            messageWithColor(buf2, &itemMessageColor, 0);
            if (uncurse(theItem)) {
                itemNameCase(theItem, buf, false, false, NULL, RU_ACC);
                sprintf(buf2, "злая сила покидает %s %s.", itemYour(theItem, RU_ACC), buf);
                messageWithColor(buf2, &itemMessageColor, 0);
            }
            createFlare(player.loc.x, player.loc.y, SCROLL_ENCHANTMENT_LIGHT);
            break;
        case SCROLL_RECHARGING:
            rechargeItems(STAFF | CHARM);
            break;
        case SCROLL_PROTECT_ARMOR:
            if (rogue.armor) {
                tempItem = rogue.armor;
                tempItem->flags |= ITEM_PROTECTED;
                itemNameCase(tempItem, buf2, false, false, NULL, RU_ACC);
                sprintf(buf, "защитный золотой свет окутывает %s %s.", itemYour(tempItem, RU_ACC), buf2);
                messageWithColor(buf, &itemMessageColor, 0);
                if (uncurse(tempItem)) {
                    sprintf(buf, "злая сила покидает %s %s.", itemYour(tempItem, RU_ACC), buf2);
                    messageWithColor(buf, &itemMessageColor, 0);
                }
            } else {
                message("тебя окутывает защитный золотой свет, но быстро рассеивается.", 0);
            }
            createFlare(player.loc.x, player.loc.y, SCROLL_PROTECTION_LIGHT);
            break;
        case SCROLL_PROTECT_WEAPON:
            if (rogue.weapon) {
                tempItem = rogue.weapon;
                tempItem->flags |= ITEM_PROTECTED;
                itemNameCase(tempItem, buf2, false, false, NULL, RU_ACC);
                sprintf(buf, "защитный золотой свет окутывает %s %s.", itemYour(tempItem, RU_ACC), buf2);
                messageWithColor(buf, &itemMessageColor, 0);
                if (uncurse(tempItem)) {
                    sprintf(buf, "злая сила покидает %s %s.", itemYour(tempItem, RU_ACC), buf2);
                    messageWithColor(buf, &itemMessageColor, 0);
                }
                if (rogue.weapon->quiverNumber) {
                    rogue.weapon->quiverNumber = rand_range(1, 60000);
                }
            } else {
                message("защитный золотой свет окутывает твои пустые руки, но быстро рассеивается.", 0);
            }
            createFlare(player.loc.x, player.loc.y, SCROLL_PROTECTION_LIGHT);
            break;
        case SCROLL_SANCTUARY:
            spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_SACRED_GLYPHS], true, false);
            messageWithColor("разноцветные струи дугой опадают на землю и оставляют на ней светящиеся знаки.", &itemMessageColor, 0);
            break;
        case SCROLL_MAGIC_MAPPING:
            confirmMessages();
            messageWithColor("на этом свитке - карта!", &itemMessageColor, 0);
            for (i=0; i<DCOLS; i++) {
                for (j=0; j<DROWS; j++) {
                    if (cellHasTMFlag((pos){ i, j }, TM_IS_SECRET)) {
                        discover(i, j);
                        magicMapCell(i, j);
                        pmap[i][j].flags &= ~(STABLE_MEMORY | DISCOVERED);
                    }
                }
            }
            for (i=0; i<DCOLS; i++) {
                for (j=0; j<DROWS; j++) {
                    if (!(pmap[i][j].flags & DISCOVERED) && pmap[i][j].layers[DUNGEON] != GRANITE) {
                        magicMapCell(i, j);
                    }
                }
            }
            for (i=0; i<DCOLS; i++) {
                for (j=0; j<DROWS; j++) {
                    if (!(cellHasTerrainFlag((pos){ i, j }, T_IS_DF_TRAP))) {
                        pmap[i][j].flags |= KNOWN_TO_BE_TRAP_FREE;
                    }
                }
            }
            colorFlash(&magicMapFlashColor, 0, MAGIC_MAPPED, 15, DCOLS + DROWS, player.loc.x, player.loc.y);
            break;
        case SCROLL_AGGRAVATE_MONSTER:
            aggravateMonsters(DCOLS + DROWS, player.loc.x, player.loc.y, &gray);
            message("свиток издаёт пронзительный визг, и эхо разносит его по всему подземелью!", 0);
            break;
        case SCROLL_SUMMON_MONSTER:
            for (j=0; j<25 && numberOfMonsters < 3; j++) {
                for (i=0; i<8; i++) {
                    x = player.loc.x + nbDirs[i][0];
                    y = player.loc.y + nbDirs[i][1];
                    if (!cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_PASSABILITY) && !(pmap[x][y].flags & HAS_MONSTER)
                        && rand_percent(10) && (numberOfMonsters < 3)) {
                        monst = spawnHorde(0, (pos){ x, y }, (HORDE_LEADER_CAPTIVE | HORDE_NO_PERIODIC_SPAWN | HORDE_IS_SUMMONED | HORDE_MACHINE_ONLY), 0);
                        if (monst) {
                            // refreshDungeonCell((pos){ x, y });
                            // monst->creatureState = MONSTER_TRACKING_SCENT;
                            // monst->ticksUntilTurn = player.movementSpeed;
                            wakeUp(monst);
                            fadeInMonster(monst);
                            numberOfMonsters++;
                        }
                    }
                }
            }
            if (numberOfMonsters > 1) {
                message("ткань пространства идёт рябью, и появляются чудовища!", 0);
            } else if (numberOfMonsters == 1) {
                message("ткань пространства идёт рябью, и появляется чудовище!", 0);
            } else {
                message("ткань пространства вокруг тебя бурлит, но ничего не происходит.", 0);
            }
            break;
        case SCROLL_NEGATION:
            negationBlast("свиток", DCOLS);
            break;
        case SCROLL_SHATTERING:
            messageWithColor("свиток испускает волну бирюзового света, пронзающую стены вокруг!", &itemMessageColor, 0);
            crystalize(9);
            break;
        case SCROLL_DISCORD:
            discordBlast("свиток", DCOLS);
            break;
    }

    // all scrolls auto-identify on use
    autoIdentify(theScroll);

    return true;
}

static void detectMagicOnItem(item *theItem) {
    if (theItem->category & HAS_INTRINSIC_POLARITY) {
        itemTable *theItemTable = tableForItemCategory(theItem->category);
        theItemTable[theItem->kind].magicPolarityRevealed = true;
    }
    theItem->flags |= ITEM_MAGIC_DETECTED;
    if ((theItem->category & (WEAPON | ARMOR))
        && theItem->enchant1 == 0
        && !(theItem->flags & ITEM_RUNIC)) {

        identify(theItem);
    }
}

boolean drinkPotion(item *theItem) {
    item *tempItem = NULL;
    char buf[1000] = "";
    int magnitude;

    brogueAssert(rogue.RNG == RNG_SUBSTANTIVE);

    itemTable potionKind = tableForItemCategory(theItem->category)[theItem->kind];

    if (magicCharDiscoverySuffix(theItem->category, theItem->kind) == -1
        && ((theItem->flags & ITEM_MAGIC_DETECTED) || potionKind.identified)) {

        if (potionKind.identified) {
            sprintf(buf,"Точно выпить зелье %s?", potionKind.name);
        } else {
            sprintf(buf,"Точно выпить проклятое зелье?");
        }
        if (!confirm(buf, false)) {
            return false;
        }
    }

    confirmMessages();
    magnitude = randClump(potionKind.range);

    switch (theItem->kind) {
        case POTION_LIFE:
            sprintf(buf, "%sтвоё максимальное здоровье растёт на %i%%.",
                    ((player.currentHP < player.info.maxHP) ? "ты полностью исцеляешься, и " : ""),
                    (player.info.maxHP + magnitude) * 100 / player.info.maxHP - 100);

            player.info.maxHP += magnitude;
            heal(&player, 100, true);
            updatePlayerRegenerationDelay();
            messageWithColor(buf, &advancementMessageColor, 0);
            break;
        case POTION_HALLUCINATION:
            player.status[STATUS_HALLUCINATING] = player.maxStatus[STATUS_HALLUCINATING] = magnitude;
            message("всё вокруг переливается цветами! Стены поют!", 0);
            break;
        case POTION_INCINERATION:
            //colorFlash(&darkOrange, 0, IN_FIELD_OF_VIEW, 4, 4, player.loc.x, player.loc.y);
            message("едва ты откупориваешь колбу, она взрывается пламенем!", 0);
            spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_INCINERATION_POTION], true, false);
            exposeCreatureToFire(&player);
            break;
        case POTION_DARKNESS:
            player.status[STATUS_DARKNESS] = max(magnitude, player.status[STATUS_DARKNESS]);
            player.maxStatus[STATUS_DARKNESS] = max(magnitude, player.maxStatus[STATUS_DARKNESS]);
            updateMinersLightRadius();
            updateVision(true);
            message("в глазах мерцает: тебя окутывает покров тьмы!", 0);
            break;
        case POTION_DESCENT:
            colorFlash(&darkBlue, 0, IN_FIELD_OF_VIEW, 3, 3, player.loc.x, player.loc.y);
            message("из колбы валит пар, и пол исчезает!", 0);
            spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_HOLE_POTION], true, false);
            if (!player.status[STATUS_LEVITATING]) {
                player.bookkeepingFlags |= MB_IS_FALLING;
            }
            break;
        case POTION_STRENGTH:
            rogue.strength += magnitude;
            if (player.status[STATUS_WEAKENED]) {
                player.status[STATUS_WEAKENED] = 1;
            }
            //Needed to make potion have immediate effect
            player.weaknessAmount = 0;
            updateEncumbrance();
            messageWithColor("по телу разливается новая сила.", &advancementMessageColor, 0);
            createFlare(player.loc.x, player.loc.y, POTION_STRENGTH_LIGHT);
            break;
        case POTION_POISON:
            spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_POISON_GAS_CLOUD_POTION], true, false);
            message("из открытой колбы вырывается едкий газ!", 0);
            break;
        case POTION_PARALYSIS:
            spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_PARALYSIS_GAS_CLOUD_POTION], true, false);
            message("из открытой колбы вырывается облако розового газа, и твои мышцы цепенеют!", 0);
            break;
        case POTION_TELEPATHY:
            makePlayerTelepathic(magnitude);
            break;
        case POTION_LEVITATION:
            player.status[STATUS_LEVITATING] = player.maxStatus[STATUS_LEVITATING] = magnitude;
            player.bookkeepingFlags &= ~MB_SEIZED; // break free of holding monsters
            message("ты взмываешь в воздух!", 0);
            break;
        case POTION_CONFUSION:
            spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_CONFUSION_GAS_CLOUD_POTION], true, false);
            message("из открытой колбы вырывается мерцающее облако радужного газа!", 0);
            break;
        case POTION_LICHEN:
            message("из открытой колбы вырывается горсть крошечных спор!", 0);
            spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_LICHEN_PLANTED], true, false);
            break;
        case POTION_DETECT_MAGIC: {
            boolean hadEffectOnLevel = false;
            boolean hadEffectOnPack = false;
            for (tempItem = floorItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
                if (tempItem->category & CAN_BE_DETECTED) {
                    detectMagicOnItem(tempItem);
                    if (itemMagicPolarity(tempItem)) {
                        pmapAt(tempItem->loc)->flags |= ITEM_DETECTED;
                        hadEffectOnLevel = true;
                        refreshDungeonCell(tempItem->loc);
                    }
                }
            }
            for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
                creature *monst = nextCreature(&it);
                if (monst->carriedItem && (monst->carriedItem->category & CAN_BE_DETECTED)) {
                    detectMagicOnItem(monst->carriedItem);
                    if (itemMagicPolarity(monst->carriedItem)) {
                        hadEffectOnLevel = true;
                        refreshDungeonCell(monst->loc);
                    }
                }
            }
            for (tempItem = packItems->nextItem; tempItem != NULL; tempItem = tempItem->nextItem) {
                if (tempItem->category & CAN_BE_DETECTED) {
                    detectMagicOnItem(tempItem);
                    if (itemMagicPolarity(tempItem)) {
                        if (tempItem != theItem && (tempItem->flags & ITEM_MAGIC_DETECTED)) {
                            // Don't allow the potion of detect magic to detect itself.
                            hadEffectOnPack = true;
                        }
                    }
                }
            }
            if (hadEffectOnLevel || hadEffectOnPack) {
                tryIdentifyLastItemKinds(HAS_INTRINSIC_POLARITY);
                if (hadEffectOnLevel && hadEffectOnPack) {
                    message("каким-то образом ты чувствуешь присутствие магии на уровне и в рюкзаке.", 0);
                } else if (hadEffectOnLevel) {
                    message("каким-то образом ты чувствуешь присутствие магии на уровне.", 0);
                } else {
                    message("каким-то образом ты чувствуешь присутствие магии в рюкзаке.", 0);
                }
            } else {
                message("каким-то образом ты чувствуешь, что магии нет ни на уровне, ни в рюкзаке.", 0);
            }
            break;
        }
        case POTION_HASTE_SELF:
            haste(&player, magnitude);
            break;
        case POTION_FIRE_IMMUNITY:
            player.status[STATUS_IMMUNE_TO_FIRE] = player.maxStatus[STATUS_IMMUNE_TO_FIRE] = magnitude;
            if (player.status[STATUS_BURNING]) {
                extinguishFireOnCreature(&player);
            }
            message("тебя обдаёт приятным ветерком, и ты больше не боишься огня.", 0);
            break;
        case POTION_INVISIBILITY:
            player.status[STATUS_INVISIBLE] = player.maxStatus[STATUS_INVISIBLE] = magnitude;
            message("ты вздрагиваешь: по спине пробегает холодок.", 0);
            break;
        default:
            message("ты чувствуешь себя очень странно, будто тело не знает, как на это ответить!", REQUIRE_ACKNOWLEDGMENT);
    }

    if (!potionKind.identified) {
        autoIdentify(theItem);
    }

    recordApplyItemCommand(theItem);
    consumePackItem(theItem);
    return true;
}

// Used for the Discoveries screen. Returns a number: 1 == good, -1 == bad, 0 == could go either way.
short magicCharDiscoverySuffix(short category, short kind) {
    short result = 0;

    switch (category) {
        case SCROLL:
            switch (kind) {
                case SCROLL_AGGRAVATE_MONSTER:
                case SCROLL_SUMMON_MONSTER:
                    result = -1;
                    break;
                default:
                    result = 1;
                    break;
            }
            break;
        case POTION:
            switch (kind) {
                case POTION_HALLUCINATION:
                case POTION_INCINERATION:
                case POTION_DESCENT:
                case POTION_POISON:
                case POTION_PARALYSIS:
                case POTION_CONFUSION:
                case POTION_LICHEN:
                case POTION_DARKNESS:
                    result = -1;
                    break;
                default:
                    result = 1;
                    break;
            }
            break;
        case WAND:
        case STAFF:
            if (boltCatalog[tableForItemCategory(category)[kind].power].flags & (BF_TARGET_ALLIES)) {
                result = -1;
            } else {
                result = 1;
            }
            break;
        case RING:
            result = 0;
            break;
        case CHARM:
            result = 1;
            break;
    }
    return result;
}

/* Returns
-1 if the item is of bad magic
 0 if it is neutral
 1 if it is of good magic */
int itemMagicPolarity(const item *theItem) {
    itemTable *theItemTable = tableForItemCategory(theItem->category);
    switch (theItem->category) {
        case WEAPON:
        case ARMOR:
            if ((theItem->flags & ITEM_CURSED) || theItem->enchant1 < 0) {
                return MAGIC_POLARITY_MALEVOLENT;
            } else if (theItem->enchant1 > 0) {
                return MAGIC_POLARITY_BENEVOLENT;
            }
            return MAGIC_POLARITY_NEUTRAL;
        case WAND:
            if (theItem->charges == 0) {
                return MAGIC_POLARITY_NEUTRAL;
            }
        case SCROLL:
        case POTION:
        case CHARM:
        case STAFF:
            return theItemTable[theItem->kind].magicPolarity;
        case RING:
            if (theItem->flags & ITEM_CURSED || theItem->enchant1 < 0) {
                return MAGIC_POLARITY_MALEVOLENT;
            } else if (theItem->enchant1 > 0) {
                return MAGIC_POLARITY_BENEVOLENT;
            } else {
                return MAGIC_POLARITY_NEUTRAL;
            }
        case AMULET:
            return MAGIC_POLARITY_BENEVOLENT;
        default:
            return MAGIC_POLARITY_NEUTRAL;
    }
}

void unequip(item *theItem) {
    char buf[COLS * 3], buf2[COLS * 3];
    unsigned char command[3];

    command[0] = UNEQUIP_KEY;
    if (theItem == NULL) {
        theItem = promptForItemOfType(ALL_ITEMS, ITEM_EQUIPPED, 0,
                                      KEYBOARD_LABELS ? "Снять что? (a-z; <esc> - отмена)" : "Снять что?",
                                      true);
    }
    if (theItem == NULL) {
        return;
    }

    command[1] = theItem->inventoryLetter;
    command[2] = '\0';

    if (!(theItem->flags & ITEM_EQUIPPED)) {
        itemName(theItem, buf2, false, false, NULL);
        sprintf(buf, "%s %s и так не использу%s.",
                itemYour(theItem, RU_NOM),
                buf2,
                itemEnding(theItem, "ется", "ется", "ется", "ются"));
        confirmMessages();
        messageWithColor(buf, &itemMessageColor, 0);
        return;
    } else {
        if (!unequipItem(theItem, false)) {
            return; // cursed
        }
        recordKeystrokeSequence(command);
        itemNameCase(theItem, buf2, true, true, NULL, RU_ACC);
        if (strLenWithoutEscapes(buf2) > 52) {
            itemNameCase(theItem, buf2, false, true, NULL, RU_ACC);
        }
        confirmMessages();
        sprintf(buf, "ты %s %s.", (theItem->category & WEAPON ? "убираешь" : "снимаешь"), buf2);
        messageWithColor(buf, &itemMessageColor, 0);
    }
    playerTurnEnded();
}

static boolean canDrop(void) {
    if (cellHasTerrainFlag(player.loc, T_OBSTRUCTS_ITEMS)) {
        return false;
    }
    return true;
}

void drop(item *theItem) {
    char buf[COLS * 3], buf2[COLS * 3];
    unsigned char command[3];

    command[0] = DROP_KEY;
    if (theItem == NULL) {
        theItem = promptForItemOfType(ALL_ITEMS, 0, 0,
                                      KEYBOARD_LABELS ? "Положить что? (a-z, shift - подробнее; <esc> - отмена)" : "Положить что?",
                                      true);
    }
    if (theItem == NULL) {
        return;
    }
    command[1] = theItem->inventoryLetter;
    command[2] = '\0';

    if ((theItem->flags & ITEM_EQUIPPED) && (theItem->flags & ITEM_CURSED)) {
        itemName(theItem, buf2, false, false, NULL);
        sprintf(buf, "не получается: похоже, %s %s проклят%s.", itemYour(theItem, RU_NOM), buf2,
                itemEnding(theItem, "", "а", "о", "ы"));
        confirmMessages();
        messageWithColor(buf, &itemMessageColor, 0);
    } else if (canDrop()) {
        recordKeystrokeSequence(command);
        if (theItem->flags & ITEM_EQUIPPED) {
            unequipItem(theItem, false);
        }
        theItem = dropItem(theItem); // This is where it gets dropped.
        theItem->flags |= ITEM_PLAYER_AVOIDS; // Try not to pick up stuff you've already dropped.
        itemNameCase(theItem, buf2, true, true, NULL, RU_ACC);
        sprintf(buf, "Ты положил %s.", buf2);
        messageWithColor(buf, &itemMessageColor, 0);
        playerTurnEnded();
    } else {
        confirmMessages();
        message("Здесь уже что-то лежит.", 0);
    }
}

item *promptForItemOfType(unsigned short category,
                          unsigned long requiredFlags,
                          unsigned long forbiddenFlags,
                          char *prompt,
                          boolean allowInventoryActions) {
    char keystroke;
    item *theItem;

    if (!numberOfMatchingPackItems(ALL_ITEMS, requiredFlags, forbiddenFlags, true)) {
        return NULL;
    }

    temporaryMessage(prompt, 0);

    keystroke = displayInventory(category, requiredFlags, forbiddenFlags, false, allowInventoryActions);

    if (!keystroke) {
        // This can happen if the player does an action with an item directly from the inventory screen via a button.
        return NULL;
    }

    if (keystroke < 'a' || keystroke > 'z') {
        confirmMessages();
        if (keystroke != ESCAPE_KEY && keystroke != ACKNOWLEDGE_KEY) {
            message("Неверный выбор.", 0);
        }
        return NULL;
    }

    theItem = itemOfPackLetter(keystroke);
    if (theItem == NULL) {
        confirmMessages();
        message("Нет такого предмета.", 0);
        return NULL;
    }

    return theItem;
}

item *itemOfPackLetter(char letter) {
    item *theItem;
    for (theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        if (theItem->inventoryLetter == letter) {
            return theItem;
        }
    }
    return NULL;
}

item *itemAtLoc(pos loc) {
    item *theItem;

    if (!(pmapAt(loc)->flags & HAS_ITEM)) {
        return NULL; // easy optimization
    }
    for (theItem = floorItems->nextItem; theItem != NULL && !posEq(theItem->loc, loc); theItem = theItem->nextItem);
    if (theItem == NULL) {
        pmapAt(loc)->flags &= ~HAS_ITEM;
        hiliteCell(loc.x, loc.y, &white, 75, true);
        rogue.automationActive = false;
        message("ОШИБКА: здесь должен был лежать предмет, но его не нашлось.", REQUIRE_ACKNOWLEDGMENT);
        refreshDungeonCell(loc);
    }
    return theItem;
}

item *dropItem(item *theItem) {
    item *itemFromTopOfStack, *itemOnFloor;

    if (cellHasTerrainFlag(player.loc, T_OBSTRUCTS_ITEMS)) {
        return NULL;
    }

    itemOnFloor = itemAtLoc(player.loc);

    if (theItem->quantity > 1 && !(theItem->category & (WEAPON | GEM))) { // peel off the top item and drop it
        itemFromTopOfStack = generateItem(ALL_ITEMS, -1);
        *itemFromTopOfStack = *theItem; // clone the item
        theItem->quantity--;
        itemFromTopOfStack->quantity = 1;
        if (itemOnFloor) {
            itemOnFloor->inventoryLetter = theItem->inventoryLetter; // just in case all letters are taken
            pickUpItemAt(player.loc);
        }
        placeItemAt(itemFromTopOfStack, player.loc);
        return itemFromTopOfStack;
    } else { // drop the entire item
        if (rogue.swappedIn == theItem || rogue.swappedOut == theItem) {
            rogue.swappedIn = NULL;
            rogue.swappedOut = NULL;
        }
        removeItemFromChain(theItem, packItems);
        if (itemOnFloor) {
            itemOnFloor->inventoryLetter = theItem->inventoryLetter;
            pickUpItemAt(player.loc);
        }
        placeItemAt(theItem, player.loc);
        return theItem;
    }
}

void recalculateEquipmentBonuses(void) {
    fixpt enchant;
    item *theItem;
    if (rogue.weapon) {
        theItem = rogue.weapon;
        enchant = netEnchant(theItem);
        player.info.damage = theItem->damage;
        player.info.damage.lowerBound = player.info.damage.lowerBound * damageFraction(enchant) / FP_FACTOR;
        player.info.damage.upperBound = player.info.damage.upperBound * damageFraction(enchant) / FP_FACTOR;
        if (player.info.damage.lowerBound < 1) {
            player.info.damage.lowerBound = 1;
        }
        if (player.info.damage.upperBound < 1) {
            player.info.damage.upperBound = 1;
        }
    }

    if (rogue.armor) {
        theItem = rogue.armor;
        enchant = netEnchant(theItem);
        enchant -= player.status[STATUS_DONNING] * FP_FACTOR;
        player.info.defense = (theItem->armor * FP_FACTOR + enchant * 10) / FP_FACTOR;
        if (player.info.defense < 0) {
            player.info.defense = 0;
        }
    }
}

// Returns true on success, false otherwise (for example, if failing to remove
// a cursed item) If something must be first unequipped and it is not clear
// what, unequipHint will be used if passed.
boolean equipItem(item *theItem, boolean force, item *unequipHint) {
    char buf1[COLS * 3], buf2[COLS * 3], buf3[COLS * 3];
    item *previouslyEquippedItem = NULL;

    if ((theItem->category & RING) && (theItem->flags & ITEM_EQUIPPED)) {
        return false;
    }

    if (theItem->category & WEAPON) {
        previouslyEquippedItem = rogue.weapon;
    } else if (theItem->category & ARMOR) {
        previouslyEquippedItem = rogue.armor;
    } else if (theItem->category & RING
              && unequipHint && rogue.ringLeft && rogue.ringRight
              && (unequipHint == rogue.ringLeft || unequipHint == rogue.ringRight)) {
        previouslyEquippedItem = unequipHint;
    }

    if (previouslyEquippedItem && !unequipItem(previouslyEquippedItem, force)) {
        return false; // already using a cursed item
    }
    if (theItem->category & WEAPON) {
        rogue.weapon = theItem;
        strengthCheck(theItem, !force);
    } else if (theItem->category & ARMOR) {
        if (!force) {
            player.status[STATUS_DONNING] = player.maxStatus[STATUS_DONNING] = theItem->armor / 10;
        }
        rogue.armor = theItem;
        strengthCheck(theItem, !force);
    } else if (theItem->category & RING) {
        if (rogue.ringLeft && rogue.ringRight) {
            return false; // no available ring slot and no hint, see equip()
        }
        if (rogue.ringLeft) {
            rogue.ringRight = theItem;
        } else {
            rogue.ringLeft = theItem;
        }
        updateRingBonuses();
        if (theItem->kind == RING_CLAIRVOYANCE) {
            updateClairvoyance();
            displayLevel();
            identifyItemKind(theItem);
        } else if (theItem->kind == RING_LIGHT
                   || theItem->kind == RING_STEALTH) {
            identifyItemKind(theItem);
        }
        updateEncumbrance();
    }
    theItem->flags |= ITEM_EQUIPPED;

    itemName(theItem, buf2, true, true, NULL);

    if (!force) {
        if (previouslyEquippedItem) {
            itemNameCase(previouslyEquippedItem, buf3, false, false, NULL, RU_GEN);
            sprintf(buf1, "Теперь %s %s вместо %s %s.", (theItem->category & WEAPON ? "в руках" : "на тебе"), buf2,
                    itemYour(previouslyEquippedItem, RU_GEN), buf3);
        } else {
            sprintf(buf1, "Теперь %s %s.", (theItem->category & WEAPON ? "в руках" : "на тебе"), buf2);
        }

        confirmMessages();
        messageWithColor(buf1, &itemMessageColor, false);

        if (theItem->flags & ITEM_CURSED) {
            itemName(theItem, buf2, false, false, NULL);
            switch(theItem->category) {
                case WEAPON:
                    itemNameCase(theItem, buf2, false, false, NULL, RU_ACC);
                    sprintf(buf1, "ты морщишься: рука невольно стискивает %s %s.", itemYour(theItem, RU_ACC), buf2);
                    break;
                case ARMOR:
                    sprintf(buf1, "%s %s болезненно сдавливает тебя.", itemYour(theItem, RU_NOM), buf2);
                    break;
                case RING:
                    sprintf(buf1, "%s %s болезненно сжимает палец.", itemYour(theItem, RU_NOM), buf2);
                    break;
                default:
                    sprintf(buf1, "%s %s сковывает тебя злой силой.", itemYour(theItem, RU_NOM), buf2);
                    break;
            }
            messageWithColor(buf1, &itemMessageColor, 0);
        }
    }

    return true;
}

// Returns true on success, false otherwise (for example, if cursed and not forced)
boolean unequipItem(item *theItem, boolean force) {
    char buf[COLS * 3], buf2[COLS * 3];

    if (theItem == NULL || !(theItem->flags & ITEM_EQUIPPED)) {
        return false;
    }
    if ((theItem->flags & ITEM_CURSED) && !force) {
        itemName(theItem, buf2, false, false, NULL);
        sprintf(buf, "не получается: похоже, %s %s проклят%s.",
                itemYour(theItem, RU_NOM),
                buf2,
                itemEnding(theItem, "", "а", "о", "ы"));
        confirmMessages();
        messageWithColor(buf, &itemMessageColor, 0);
        return false;
    }
    theItem->flags &= ~ITEM_EQUIPPED;
    if (theItem->category & WEAPON) {
        player.info.damage.lowerBound = 1;
        player.info.damage.upperBound = 2;
        player.info.damage.clumpFactor = 1;
        rogue.weapon = NULL;
    }
    if (theItem->category & ARMOR) {
        player.info.defense = 0;
        rogue.armor = NULL;
        player.status[STATUS_DONNING] = 0;
    }
    if (theItem->category & RING) {
        if (rogue.ringLeft == theItem) {
            rogue.ringLeft = NULL;
        } else if (rogue.ringRight == theItem) {
            rogue.ringRight = NULL;
        }
        updateRingBonuses();
        if (theItem->kind == RING_CLAIRVOYANCE) {
            updateClairvoyance();
            updateFieldOfViewDisplay(false, false);
            updateClairvoyance(); // Yes, we have to call this a second time.
            displayLevel();
        }
    }
    updateEncumbrance();
    return true;
}

void updateRingBonuses(void) {
    short i;
    item *rings[2] = {rogue.ringLeft, rogue.ringRight};

    rogue.clairvoyance = rogue.stealthBonus = rogue.transference
    = rogue.awarenessBonus = rogue.regenerationBonus = rogue.wisdomBonus = rogue.reaping = 0;
    rogue.lightMultiplier = 1;

    for (i=0; i<= 1; i++) {
        if (rings[i]) {
            switch (rings[i]->kind) {
                case RING_CLAIRVOYANCE:
                    rogue.clairvoyance += effectiveRingEnchant(rings[i]);
                    break;
                case RING_STEALTH:
                    rogue.stealthBonus += effectiveRingEnchant(rings[i]);
                    break;
                case RING_REGENERATION:
                    rogue.regenerationBonus += effectiveRingEnchant(rings[i]);
                    break;
                case RING_TRANSFERENCE:
                    rogue.transference += effectiveRingEnchant(rings[i]);
                    break;
                case RING_LIGHT:
                    rogue.lightMultiplier += effectiveRingEnchant(rings[i]);
                    break;
                case RING_AWARENESS:
                    rogue.awarenessBonus += 20 * effectiveRingEnchant(rings[i]);
                    break;
                case RING_WISDOM:
                    rogue.wisdomBonus += effectiveRingEnchant(rings[i]);
                    break;
                case RING_REAPING:
                    rogue.reaping += effectiveRingEnchant(rings[i]);
                    break;
            }
        }
    }

    if (rogue.lightMultiplier <= 0) {
        rogue.lightMultiplier--; // because it starts at positive 1 instead of 0
    }

    updateMinersLightRadius();
    updatePlayerRegenerationDelay();

    if (rogue.stealthBonus < 0) {
        rogue.stealthBonus *= 4;
    }
}

void updatePlayerRegenerationDelay(void) {
    short maxHP;
    long turnsForFull; // In thousandths of a turn.
    maxHP = player.info.maxHP;
    turnsForFull = turnsForFullRegenInThousandths(rogue.regenerationBonus * FP_FACTOR);

    player.regenPerTurn = 0;
    while (maxHP > turnsForFull / 1000) {
        player.regenPerTurn++;
        maxHP -= turnsForFull / 1000;
    }

    player.info.turnsBetweenRegen = (turnsForFull / maxHP);
    // DEBUG printf("\nTurnsForFull: %i; regenPerTurn: %i; (thousandths of) turnsBetweenRegen: %i", turnsForFull, player.regenPerTurn, player.info.turnsBetweenRegen);
}

boolean removeItemFromChain(item *theItem, item *theChain) {
    item *previousItem;

    for (previousItem = theChain;
         previousItem->nextItem;
         previousItem = previousItem->nextItem) {
        if (previousItem->nextItem == theItem) {
            previousItem->nextItem = theItem->nextItem;
            return true;
        }
    }
    return false;
}

void addItemToChain(item *theItem, item *theChain) {
    theItem->nextItem = theChain->nextItem;
    theChain->nextItem = theItem;
}

void deleteItem(item *theItem) {
    free(theItem);
}

void deleteItemList(item *theItem) {
    while (theItem != NULL) {
        item *nextItem = theItem->nextItem;
        deleteItem(theItem);
        theItem = nextItem;
    }
}

static void resetItemTableEntry(itemTable *theEntry) {
    theEntry->identified = false;
    theEntry->magicPolarityRevealed = false;
    theEntry->called = false;
    theEntry->callTitle[0] = '\0';
}

void shuffleFlavors(void) {
    short i, j, randIndex, randNumber;
    char buf[COLS];

    for (i=0; i<gameConst->numberPotionKinds; i++) {
        resetItemTableEntry(potionTable + i);
    }
    for (i=0; i<NUMBER_STAFF_KINDS; i++) {
        resetItemTableEntry(staffTable+ i);
    }
    for (i=0; i<gameConst->numberWandKinds; i++) {
        resetItemTableEntry(wandTable + i);
    }
    for (i=0; i<gameConst->numberScrollKinds; i++) {
        resetItemTableEntry(scrollTable + i);
    }
    for (i=0; i<NUMBER_RING_KINDS; i++) {
        resetItemTableEntry(ringTable + i);
    }

    for (i=0; i<NUMBER_ITEM_COLORS; i++) {
        strcpy(itemColors[i], itemColorsRef[i]);
    }
    for (i=0; i<NUMBER_ITEM_COLORS; i++) {
        randIndex = rand_range(0, NUMBER_ITEM_COLORS - 1);
        if (randIndex != i) {
            strcpy(buf, itemColors[i]);
            strcpy(itemColors[i], itemColors[randIndex]);
            strcpy(itemColors[randIndex], buf);
        }
    }

    for (i=0; i<NUMBER_ITEM_WOODS; i++) {
        strcpy(itemWoods[i], itemWoodsRef[i]);
    }
    for (i=0; i<NUMBER_ITEM_WOODS; i++) {
        randIndex = rand_range(0, NUMBER_ITEM_WOODS - 1);
        if (randIndex != i) {
            strcpy(buf, itemWoods[i]);
            strcpy(itemWoods[i], itemWoods[randIndex]);
            strcpy(itemWoods[randIndex], buf);
        }
    }

    for (i=0; i<NUMBER_ITEM_GEMS; i++) {
        strcpy(itemGems[i], itemGemsRef[i]);
    }
    for (i=0; i<NUMBER_ITEM_GEMS; i++) {
        randIndex = rand_range(0, NUMBER_ITEM_GEMS - 1);
        if (randIndex != i) {
            strcpy(buf, itemGems[i]);
            strcpy(itemGems[i], itemGems[randIndex]);
            strcpy(itemGems[randIndex], buf);
        }
    }

    for (i=0; i<NUMBER_ITEM_METALS; i++) {
        strcpy(itemMetals[i], itemMetalsRef[i]);
    }
    for (i=0; i<NUMBER_ITEM_METALS; i++) {
        randIndex = rand_range(0, NUMBER_ITEM_METALS - 1);
        if (randIndex != i) {
            strcpy(buf, itemMetals[i]);
            strcpy(itemMetals[i], itemMetals[randIndex]);
            strcpy(itemMetals[randIndex], buf);
        }
    }

    for (i=0; i<NUMBER_ITEM_TITLES; i++) {
        itemTitles[i][0] = '\0';
        randNumber = rand_range(3, 4);
        for (j=0; j<randNumber; j++) {
            randIndex = rand_range(0, NUMBER_TITLE_PHONEMES - 1);
            strcpy(buf, itemTitles[i]);
            sprintf(itemTitles[i], "%s%s%s", buf, ((rand_percent(50) && j>0) ? " " : ""), titlePhonemes[randIndex]);
        }
    }
}

unsigned long itemValue(const item *theItem) {
    switch (theItem->category) {
        case AMULET:
            return 35000;
            break;
        case GEM:
            return 5000 * theItem->quantity;
            break;
        default:
            return 0;
            break;
    }
}
