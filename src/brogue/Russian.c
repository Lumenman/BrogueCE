/*
 *  Russian.c
 *  Russian grammar for the translation: noun cases and grammatical gender.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Affero General Public License as
 *  published by the Free Software Foundation, either version 3 of the
 *  License, or (at your option) any later version.
 */

#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"

typedef struct ruNoun {
    enum ruGender gender;
    const char *forms[RU_CASES]; // nominative, genitive, dative, accusative, instrumental, prepositional
} ruNoun;

// Every monster name the game can show, keyed by its nominative form.
// A name that is not here declines by its first word (see ruFind), e.g. "двойник крысы".
static const ruNoun nouns[] = {
    {RU_FEM,  {"крыса", "крысы", "крысе", "крысу", "крысой", "крысе"}},
    {RU_MASC, {"кобольд", "кобольда", "кобольду", "кобольда", "кобольдом", "кобольде"}},
    {RU_MASC, {"шакал", "шакала", "шакалу", "шакала", "шакалом", "шакале"}},
    {RU_MASC, {"угорь", "угря", "угрю", "угря", "угрём", "угре"}},
    {RU_FEM,  {"мартышка", "мартышки", "мартышке", "мартышку", "мартышкой", "мартышке"}},
    {RU_MASC, {"пузырь", "пузыря", "пузырю", "пузыря", "пузырём", "пузыре"}},
    {RU_MASC, {"провальный пузырь", "провального пузыря", "провальному пузырю", "провального пузыря", "провальным пузырём", "провальном пузыре"}},
    {RU_MASC, {"гоблин", "гоблина", "гоблину", "гоблина", "гоблином", "гоблине"}},
    {RU_MASC, {"гоблин-заклинатель", "гоблина-заклинателя", "гоблину-заклинателю", "гоблина-заклинателя", "гоблином-заклинателем", "гоблине-заклинателе"}},
    {RU_MASC, {"гоблин-мистик", "гоблина-мистика", "гоблину-мистику", "гоблина-мистика", "гоблином-мистиком", "гоблине-мистике"}},
    {RU_MASC, {"тотем гоблинов", "тотема гоблинов", "тотему гоблинов", "тотем гоблинов", "тотемом гоблинов", "тотеме гоблинов"}},
    {RU_NEUT, {"розовое желе", "розового желе", "розовому желе", "розовое желе", "розовым желе", "розовом желе"}},
    {RU_FEM,  {"жаба", "жабы", "жабе", "жабу", "жабой", "жабе"}},
    {RU_FEM,  {"летучая мышь", "летучей мыши", "летучей мыши", "летучую мышь", "летучей мышью", "летучей мыши"}},
    {RU_FEM,  {"стрелковая турель", "стрелковой турели", "стрелковой турели", "стрелковую турель", "стрелковой турелью", "стрелковой турели"}},
    {RU_MASC, {"кислотный ком", "кислотного кома", "кислотному кому", "кислотный ком", "кислотным комом", "кислотном коме"}},
    {RU_FEM,  {"сороконожка", "сороконожки", "сороконожке", "сороконожку", "сороконожкой", "сороконожке"}},
    {RU_MASC, {"огр", "огра", "огру", "огра", "огром", "огре"}},
    {RU_MASC, {"болотник", "болотника", "болотнику", "болотника", "болотником", "болотнике"}},
    {RU_MASC, {"тотем огров", "тотема огров", "тотему огров", "тотем огров", "тотемом огров", "тотеме огров"}},
    {RU_MASC, {"паук", "паука", "пауку", "паука", "пауком", "пауке"}},
    {RU_FEM,  {"искровая турель", "искровой турели", "искровой турели", "искровую турель", "искровой турелью", "искровой турели"}},
    {RU_MASC, {"блуждающий огонёк", "блуждающего огонька", "блуждающему огоньку", "блуждающий огонёк", "блуждающим огоньком", "блуждающем огоньке"}},
    {RU_NEUT, {"умертвие", "умертвия", "умертвию", "умертвие", "умертвием", "умертвии"}},
    {RU_MASC, {"зомби", "зомби", "зомби", "зомби", "зомби", "зомби"}},
    {RU_MASC, {"тролль", "тролля", "троллю", "тролля", "троллем", "тролле"}},
    {RU_MASC, {"огр-шаман", "огра-шамана", "огру-шаману", "огра-шамана", "огром-шаманом", "огре-шамане"}},
    {RU_FEM,  {"нага", "наги", "наге", "нагу", "нагой", "наге"}},
    {RU_FEM,  {"саламандра", "саламандры", "саламандре", "саламандру", "саламандрой", "саламандре"}},
    {RU_MASC, {"взрывной пузырь", "взрывного пузыря", "взрывному пузырю", "взрывного пузыря", "взрывным пузырём", "взрывном пузыре"}},
    {RU_MASC, {"дарский мечник", "дарского мечника", "дарскому мечнику", "дарского мечника", "дарским мечником", "дарском мечнике"}},
    {RU_FEM,  {"дарская жрица", "дарской жрицы", "дарской жрице", "дарскую жрицу", "дарской жрицей", "дарской жрице"}},
    {RU_MASC, {"дарский боевой маг", "дарского боевого мага", "дарскому боевому магу", "дарского боевого мага", "дарским боевым магом", "дарском боевом маге"}},
    {RU_NEUT, {"кислотное желе", "кислотного желе", "кислотному желе", "кислотное желе", "кислотным желе", "кислотном желе"}},
    {RU_MASC, {"кентавр", "кентавра", "кентавру", "кентавра", "кентавром", "кентавре"}},
    {RU_MASC, {"подземный червь", "подземного червя", "подземному червю", "подземного червя", "подземным червём", "подземном черве"}},
    {RU_MASC, {"часовой", "часового", "часовому", "часового", "часовым", "часовом"}},
    {RU_FEM,  {"ядовитая турель", "ядовитой турели", "ядовитой турели", "ядовитую турель", "ядовитой турелью", "ядовитой турели"}},
    {RU_MASC, {"кракен", "кракена", "кракену", "кракена", "кракеном", "кракене"}},
    {RU_MASC, {"лич", "лича", "личу", "лича", "личом", "личе"}},
    {RU_FEM,  {"филактерия", "филактерии", "филактерии", "филактерию", "филактерией", "филактерии"}},
    {RU_FEM,  {"пикси", "пикси", "пикси", "пикси", "пикси", "пикси"}},
    {RU_MASC, {"фантом", "фантома", "фантому", "фантома", "фантомом", "фантоме"}},
    {RU_FEM,  {"огненная турель", "огненной турели", "огненной турели", "огненную турель", "огненной турелью", "огненной турели"}},
    {RU_MASC, {"бес", "беса", "бесу", "беса", "бесом", "бесе"}},
    {RU_FEM,  {"фурия", "фурии", "фурии", "фурию", "фурией", "фурии"}},
    {RU_MASC, {"ревенант", "ревенанта", "ревенанту", "ревенанта", "ревенантом", "ревенанте"}},
    {RU_MASC, {"щупальцевый ужас", "щупальцевого ужаса", "щупальцевому ужасу", "щупальцевый ужас", "щупальцевым ужасом", "щупальцевом ужасе"}},
    {RU_MASC, {"голем", "голема", "голему", "голема", "големом", "големе"}},
    {RU_MASC, {"дракон", "дракона", "дракону", "дракона", "драконом", "драконе"}},
    {RU_MASC, {"гоблин-вождь", "гоблина-вождя", "гоблину-вождю", "гоблина-вождя", "гоблином-вождём", "гоблине-вожде"}},
    {RU_NEUT, {"чёрное желе", "чёрного желе", "чёрному желе", "чёрное желе", "чёрным желе", "чёрном желе"}},
    {RU_MASC, {"вампир", "вампира", "вампиру", "вампира", "вампиром", "вампире"}},
    {RU_MASC, {"огненный плясун", "огненного плясуна", "огненному плясуну", "огненного плясуна", "огненным плясуном", "огненном плясуне"}},
    {RU_MASC, {"призрачный клинок", "призрачного клинка", "призрачному клинку", "призрачный клинок", "призрачным клинком", "призрачном клинке"}},
    {RU_MASC, {"призрачный меч", "призрачного меча", "призрачному мечу", "призрачный меч", "призрачным мечом", "призрачном мече"}},
    {RU_MASC, {"каменный страж", "каменного стража", "каменному стражу", "каменного стража", "каменным стражем", "каменном страже"}},
    {RU_MASC, {"крылатый страж", "крылатого стража", "крылатому стражу", "крылатого стража", "крылатым стражем", "крылатом страже"}},
    {RU_MASC, {"дух-хранитель", "духа-хранителя", "духу-хранителю", "духа-хранителя", "духом-хранителем", "духе-хранителе"}},
    {RU_MASC, {"Хранитель Йендора", "Хранителя Йендора", "Хранителю Йендора", "Хранителя Йендора", "Хранителем Йендора", "Хранителе Йендора"}},
    {RU_MASC, {"зеркальный тотем", "зеркального тотема", "зеркальному тотему", "зеркальный тотем", "зеркальным тотемом", "зеркальном тотеме"}},
    {RU_MASC, {"единорог", "единорога", "единорогу", "единорога", "единорогом", "единороге"}},
    {RU_MASC, {"ифрит", "ифрита", "ифриту", "ифрита", "ифритом", "ифрите"}},
    {RU_MASC, {"феникс", "феникса", "фениксу", "феникса", "фениксом", "фениксе"}},
    {RU_NEUT, {"яйцо феникса", "яйца феникса", "яйцу феникса", "яйцо феникса", "яйцом феникса", "яйце феникса"}},
    {RU_FEM,  {"мангровая дриада", "мангровой дриады", "мангровой дриаде", "мангровую дриаду", "мангровой дриадой", "мангровой дриаде"}},

    // names given at run time: weapon and armor images, the player's clone
    {RU_MASC, {"призрачный молот", "призрачного молота", "призрачному молоту", "призрачный молот", "призрачным молотом", "призрачном молоте"}},
    {RU_FEM,  {"призрачная пика", "призрачной пики", "призрачной пике", "призрачную пику", "призрачной пикой", "призрачной пике"}},
    {RU_MASC, {"призрачный топор", "призрачного топора", "призрачному топору", "призрачный топор", "призрачным топором", "призрачном топоре"}},
    {RU_NEUT, {"призрачное оружие", "призрачного оружия", "призрачному оружию", "призрачное оружие", "призрачным оружием", "призрачном оружии"}},
    {RU_MASC, {"двойник", "двойника", "двойнику", "двойника", "двойником", "двойнике"}},
};

static const char *const youForms[RU_CASES] = {"ты", "тебя", "тебе", "тебя", "тобой", "тебе"};
static const char *const somethingForms[RU_CASES] = {"что-то", "чего-то", "чему-то", "что-то", "чем-то", "чём-то"};

// Finds the noun for a nominative name; *tail gets what follows a declined first word, else "".
static const ruNoun *ruFind(const char *nominative, const char **tail) {
    const size_t count = sizeof(nouns) / sizeof(nouns[0]);
    *tail = "";
    for (size_t i = 0; i < count; i++) {
        if (strcmp(nouns[i].forms[RU_NOM], nominative) == 0) {
            return &nouns[i];
        }
    }
    const char *space = strchr(nominative, ' ');
    if (space) {
        for (size_t i = 0; i < count; i++) {
            const char *nom = nouns[i].forms[RU_NOM];
            if (strlen(nom) == (size_t) (space - nominative) && strncmp(nom, nominative, space - nominative) == 0) {
                *tail = space;
                return &nouns[i];
            }
        }
    }
    return NULL;
}

boolean ruKnownNoun(const char *nominative) {
    const char *tail;
    return ruFind(nominative, &tail) != NULL;
}

void ruDecline(char *buf, const char *nominative, enum ruCase grammaticalCase) {
    const char *tail;
    const ruNoun *noun = ruFind(nominative, &tail);
    if (!noun) {
        strcpy(buf, nominative); // not translated yet
        return;
    }
    strcpy(buf, noun->forms[grammaticalCase]);
    strcat(buf, tail);
}

enum ruGender ruNounGender(const char *nominative) {
    const char *tail;
    const ruNoun *noun = ruFind(nominative, &tail);
    return noun ? noun->gender : RU_MASC;
}

// "твой" agreeing with a noun; animate masculine nouns take the genitive form as accusative.
static const char *ruYour(const char *nominative, enum ruCase grammaticalCase) {
    static const char *const forms[3][RU_CASES] = {
        {"твой", "твоего", "твоему", "твой", "твоим", "твоём"},
        {"твоя", "твоей", "твоей", "твою", "твоей", "твоей"},
        {"твоё", "твоего", "твоему", "твоё", "твоим", "твоём"},
    };
    const char *tail;
    const ruNoun *noun = ruFind(nominative, &tail);
    const enum ruGender gender = noun ? noun->gender : RU_MASC;
    if (grammaticalCase == RU_ACC && gender == RU_MASC
        && (!noun || strcmp(noun->forms[RU_ACC], noun->forms[RU_GEN]) == 0)) {
        return "твоего";
    }
    return forms[gender][grammaticalCase];
}

// While hallucinating, a creature shows a random name. It stays the same for the whole turn,
// so that pronouns and verb endings (monsterGender) agree with the name shown.
static const char *hallucinatedName(const creature *monst) {
    if (!player.status[STATUS_HALLUCINATING] || rogue.playbackOmniscience || player.status[STATUS_TELEPATHIC]) {
        return NULL;
    }
    unsigned long h = (unsigned long) ((uintptr_t) monst / sizeof(creature)) * 2654435761UL + rogue.playerTurnNumber;
    return monsterCatalog[1 + h % (NUMBER_MONSTER_KINDS - 1)].monsterName;
}

void monsterName(char *buf, const creature *monst, boolean includeArticle, enum ruCase grammaticalCase) {
    if (monst == &player) {
        strcpy(buf, youForms[grammaticalCase]);
        return;
    }
    if (!canSeeMonster(monst) && !rogue.playbackOmniscience) {
        strcpy(buf, somethingForms[grammaticalCase]);
        return;
    }
    if (hallucinatedName(monst)) {
        ruDecline(buf, hallucinatedName(monst), grammaticalCase);
        return;
    }
    buf[0] = '\0';
    if (includeArticle && monst->creatureState == MONSTER_ALLY) {
        strcpy(buf, ruYour(monst->info.monsterName, grammaticalCase));
        strcat(buf, " ");
    }
    ruDecline(buf + strlen(buf), monst->info.monsterName, grammaticalCase);
}

enum ruGender monsterGender(const creature *monst) {
    if (monst == &player) {
        return RU_MASC;
    }
    if (!canSeeMonster(monst) && !rogue.playbackOmniscience) {
        return RU_NEUT; // "что-то"
    }
    return ruNounGender(hallucinatedName(monst) ? hallucinatedName(monst) : monst->info.monsterName);
}
