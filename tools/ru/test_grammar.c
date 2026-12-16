// Self-check of the Russian grammar in Russian.c (adjective agreement, numerals).
// Build and run: see tools/ru/test_grammar.sh
#include "../../src/brogue/Russian.c"

creature player;
playerCharacter rogue;
creatureType monsterCatalog[NUMBER_MONSTER_KINDS];
boolean canSeeMonster(const creature *monst) { (void) monst; return true; }

static int failures = 0;

static void check(const char *adj, const char *phrase, int quantity, boolean numeral, enum ruCase c, const char *expected) {
    char out[200];
    ruForms f;
    ruCountForms(quantity, numeral, c, &f);
    ruPhrase(out, "", adj, "", phrase, &f);
    if (strcmp(out, expected) != 0) {
        printf("FAIL: %d %s %s case %d -> \"%s\", expected \"%s\"\n", quantity, adj ? adj : "", phrase, c, out, expected);
        failures++;
    }
}

static void checkPrep(const char *prep, const char *phrase, enum ruCase c, const char *expected) {
    char out[200];
    ruPrepPhrase(out, prep, phrase, c);
    if (strcmp(out, expected) != 0) {
        printf("FAIL: %s %s case %d -> \"%s\", expected \"%s\"\n", prep, phrase, c, out, expected);
        failures++;
    }
}

int main(void) {
    checkPrep("на", "земля", RU_PRE, "на земле");
    checkPrep("на", "мраморный пол", RU_PRE, "на мраморном полу");
    checkPrep("по", "шаткий верёвочный мост", RU_DAT, "по шаткому верёвочному мосту");
    checkPrep("в", "вспышка огня", RU_PRE, "во вспышке огня");
    checkPrep("в", "густые заросли", RU_PRE, "в густых зарослях");
    checkPrep("над", "железные кандалы", RU_INS, "над железными кандалами");
    checkPrep("в", "клубящееся пламя", RU_PRE, "в клубящемся пламени");
    checkPrep("от", "светящийся знак", RU_GEN, "от светящегося знака");
    checkPrep("в", "плещущаяся вода", RU_ACC, "в плещущуюся воду");
    checkPrep("над", "тлеющие угли", RU_INS, "над тлеющими углями");
    checkPrep("в", "лужа зелёной крови", RU_PRE, "в луже зелёной крови");
    checkPrep("над", "лестница вниз", RU_INS, "над лестницей вниз");
    checkPrep("из", "магический знак", RU_GEN, "из магического знака");
    checkPrep("в", "пустой гроб", RU_PRE, "в пустом гробу");
    if (strcmp(ruTerrainPrep("густая тень", false), "в") || strcmp(ruTerrainPrep("земля", false), "на")) {
        printf("FAIL: terrain preposition\n");
        failures++;
    }
    check("красный", "зелье", 1, true, RU_NOM, "красное зелье");
    check("красный", "зелье", 3, true, RU_NOM, "красных зелья");
    check("красный", "зелье", 5, true, RU_ACC, "красных зелий");
    check("красный", "зелье", 2, false, RU_INS, "красными зельями");
    check("синий", "зелье", 1, true, RU_GEN, "синего зелья");
    check("синий", "монета", 1, true, RU_ACC, "синюю монету");
    check("голубой", "жезл", 1, true, RU_NOM, "голубой жезл");
    check("голубой", "жезл", 1, true, RU_PRE, "голубом жезле");
    check("стальной", "кольцо", 1, true, RU_INS, "стальным кольцом");
    check(NULL, "боевая пика", 1, true, RU_ACC, "боевую пику");
    check(NULL, "боевой молот", 21, true, RU_NOM, "боевой молот");
    check(NULL, "метательное копьё", 12, true, RU_NOM, "метательных копий");
    check(NULL, "метательное копьё", 4, true, RU_DAT, "метательным копьям");
    check(NULL, "зелье исцеления", 1, true, RU_INS, "зельем исцеления");
    check(NULL, "золотая монета", 37, true, RU_NOM, "золотых монет");
    check(NULL, "золотая монета", 22, true, RU_ACC, "золотых монеты");
    check(NULL, "Амулет Йендора", 1, true, RU_ACC, "Амулет Йендора");
    check(NULL, "ключ от двери", 1, true, RU_INS, "ключом от двери");
    check(NULL, "кожаный доспех", 1, true, RU_GEN, "кожаного доспеха");
    check("отражённый", "молния", 1, false, RU_INS, "отражённой молнией");
    check("отражённый", "ядовитый луч", 1, false, RU_INS, "отражённым ядовитым лучом");
    check(NULL, "пламя дракона", 1, false, RU_ACC, "пламя дракона");
    check("призрачный", "секира", 1, false, RU_NOM, "призрачная секира");
    check("алый", "жидкость", 1, false, RU_NOM, "алая жидкость");
    if (ruPhraseGender("боевая пика") != RU_FEM || ruPhraseGender("зелье жизни") != RU_NEUT) {
        printf("FAIL: gender\n");
        failures++;
    }
    if (strcmp(ruPluralWord(13, "раз", "раза", "раз"), "раз") || strcmp(ruPluralWord(23, "раз", "раза", "раз"), "раза")) {
        printf("FAIL: ruPluralWord\n");
        failures++;
    }
    printf(failures ? "%d failures\n" : "all passed\n", failures);
    return failures != 0;
}
