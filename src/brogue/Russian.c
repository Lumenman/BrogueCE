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
        ruPhraseCase(buf, nominative, grammaticalCase); // unchanged if its words are unknown too
        return;
    }
    strcpy(buf, noun->forms[grammaticalCase]);
    strcat(buf, tail);
}

enum ruGender ruNounGender(const char *nominative) {
    const char *tail;
    const ruNoun *noun = ruFind(nominative, &tail);
    return noun ? noun->gender : ruPhraseGender(nominative);
}

// "твой" agreeing with a monster name; animate masculine nouns take the genitive form as accusative.
// Names outside the monster table ("призрачный молот") decline as inanimate item phrases.
static const char *ruYour(const char *nominative, enum ruCase grammaticalCase) {
    const char *tail;
    const ruNoun *noun = ruFind(nominative, &tail);
    if (noun && grammaticalCase == RU_ACC && noun->gender == RU_MASC
        && strcmp(noun->forms[RU_ACC], noun->forms[RU_GEN]) == 0) {
        return "твоего";
    }
    return ruYourForm(noun ? noun->gender : ruPhraseGender(nominative), false, grammaticalCase);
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
    const enum ruGender gender = ruNounGender(hallucinatedName(monst) ? hallucinatedName(monst) : monst->info.monsterName);
    return gender == RU_PLURAL ? RU_MASC : gender; // pronoun tables have no plural column
}

// ---- Items: nouns with plural forms, adjective agreement, numerals ----

typedef struct ruItemNoun {
    enum ruGender gender;
    const char *sg[RU_CASES];
    const char *pl[RU_CASES];
} ruItemNoun;

// The head noun of every item name; adjectives in front of it and the words after it
// ("зелье исцеления", "боевой молот") are handled by ruPhrase.
static const ruItemNoun itemNouns[] = {
    {RU_NEUT, {"зелье", "зелья", "зелью", "зелье", "зельем", "зелье"},
              {"зелья", "зелий", "зельям", "зелья", "зельями", "зельях"}},
    {RU_MASC, {"свиток", "свитка", "свитку", "свиток", "свитком", "свитке"},
              {"свитки", "свитков", "свиткам", "свитки", "свитками", "свитках"}},
    {RU_MASC, {"посох", "посоха", "посоху", "посох", "посохом", "посохе"},
              {"посохи", "посохов", "посохам", "посохи", "посохами", "посохах"}},
    {RU_MASC, {"жезл", "жезла", "жезлу", "жезл", "жезлом", "жезле"},
              {"жезлы", "жезлов", "жезлам", "жезлы", "жезлами", "жезлах"}},
    {RU_NEUT, {"кольцо", "кольца", "кольцу", "кольцо", "кольцом", "кольце"},
              {"кольца", "колец", "кольцам", "кольца", "кольцами", "кольцах"}},
    {RU_MASC, {"оберег", "оберега", "оберегу", "оберег", "оберегом", "обереге"},
              {"обереги", "оберегов", "оберегам", "обереги", "оберегами", "оберегах"}},
    {RU_MASC, {"паёк", "пайка", "пайку", "паёк", "пайком", "пайке"},
              {"пайки", "пайков", "пайкам", "пайки", "пайками", "пайках"}},
    {RU_NEUT, {"манго", "манго", "манго", "манго", "манго", "манго"},
              {"манго", "манго", "манго", "манго", "манго", "манго"}},
    {RU_FEM,  {"монета", "монеты", "монете", "монету", "монетой", "монете"},
              {"монеты", "монет", "монетам", "монеты", "монетами", "монетах"}},
    {RU_MASC, {"Амулет", "Амулета", "Амулету", "Амулет", "Амулетом", "Амулете"},
              {"Амулеты", "Амулетов", "Амулетам", "Амулеты", "Амулетами", "Амулетах"}},
    {RU_MASC, {"светокамень", "светокамня", "светокамню", "светокамень", "светокамнем", "светокамне"},
              {"светокамни", "светокамней", "светокамням", "светокамни", "светокамнями", "светокамнях"}},
    {RU_MASC, {"ключ", "ключа", "ключу", "ключ", "ключом", "ключе"},
              {"ключи", "ключей", "ключам", "ключи", "ключами", "ключах"}},
    {RU_FEM,  {"сфера", "сферы", "сфере", "сферу", "сферой", "сфере"},
              {"сферы", "сфер", "сферам", "сферы", "сферами", "сферах"}},
    {RU_FEM,  {"жидкость", "жидкости", "жидкости", "жидкость", "жидкостью", "жидкости"},
              {"жидкости", "жидкостей", "жидкостям", "жидкости", "жидкостями", "жидкостях"}},
    // bolts (boltCatalog names)
    {RU_NEUT, {"заклинание", "заклинания", "заклинанию", "заклинание", "заклинанием", "заклинании"},
              {"заклинания", "заклинаний", "заклинаниям", "заклинания", "заклинаниями", "заклинаниях"}},
    {RU_FEM,  {"магия", "магии", "магии", "магию", "магией", "магии"},
              {"магии", "магий", "магиям", "магии", "магиями", "магиях"}},
    {RU_FEM,  {"молния", "молнии", "молнии", "молнию", "молнией", "молнии"},
              {"молнии", "молний", "молниям", "молнии", "молниями", "молниях"}},
    {RU_NEUT, {"пламя", "пламени", "пламени", "пламя", "пламенем", "пламени"},
              {"пламена", "пламён", "пламенам", "пламена", "пламенами", "пламенах"}},
    {RU_MASC, {"луч", "луча", "лучу", "луч", "лучом", "луче"},
              {"лучи", "лучей", "лучам", "лучи", "лучами", "лучах"}},
    {RU_MASC, {"скачок", "скачка", "скачку", "скачок", "скачком", "скачке"},
              {"скачки", "скачков", "скачкам", "скачки", "скачками", "скачках"}},
    {RU_FEM,  {"паутина", "паутины", "паутине", "паутину", "паутиной", "паутине"},
              {"паутины", "паутин", "паутинам", "паутины", "паутинами", "паутинах"}},
    {RU_FEM,  {"искра", "искры", "искре", "искру", "искрой", "искре"},
              {"искры", "искр", "искрам", "искры", "искрами", "искрах"}},
    {RU_FEM,  {"стрела", "стрелы", "стреле", "стрелу", "стрелой", "стреле"},
              {"стрелы", "стрел", "стрелам", "стрелы", "стрелами", "стрелах"}},
    {RU_FEM,  {"лоза", "лозы", "лозе", "лозу", "лозой", "лозе"},
              {"лозы", "лоз", "лозам", "лозы", "лозами", "лозах"}},
    {RU_MASC, {"заряд", "заряда", "заряду", "заряд", "зарядом", "заряде"},
              {"заряды", "зарядов", "зарядам", "заряды", "зарядами", "зарядах"}},
    // terrain (tileCatalog descriptions); the prepositional slot holds the locative ("на полу", "на мосту")
    {RU_FEM,     {"пустота", "пустоты", "пустоте", "пустоту", "пустотой", "пустоте"}},
    {RU_FEM,     {"стена", "стены", "стене", "стену", "стеной", "стене"}},
    {RU_FEM,     {"земля", "земли", "земле", "землю", "землёй", "земле"}},
    {RU_MASC,    {"ковёр", "ковра", "ковру", "ковёр", "ковром", "ковре"}},
    {RU_MASC,    {"пол", "пола", "полу", "пол", "полом", "полу"}},
    {RU_FEM,     {"дверь", "двери", "двери", "дверь", "дверью", "двери"}},
    {RU_FEM,     {"лестница", "лестницы", "лестнице", "лестницу", "лестницей", "лестнице"}},
    {RU_MASC,    {"выход", "выхода", "выходу", "выход", "выходом", "выходе"}},
    {RU_MASC,    {"портал", "портала", "порталу", "портал", "порталом", "портале"}},
    {RU_MASC,    {"факел", "факела", "факелу", "факел", "факелом", "факеле"}},
    {RU_MASC,    {"нарост", "нароста", "наросту", "нарост", "наростом", "наросте"}},
    {RU_FEM,     {"решётка", "решётки", "решётке", "решётку", "решёткой", "решётке"}},
    {RU_FEM,     {"баррикада", "баррикады", "баррикаде", "баррикаду", "баррикадой", "баррикаде"}},
    {RU_MASC,    {"рычаг", "рычага", "рычагу", "рычаг", "рычагом", "рычаге"}},
    {RU_FEM,     {"статуя", "статуи", "статуе", "статую", "статуей", "статуе"}},
    {RU_FEM,     {"арка", "арки", "арке", "арку", "аркой", "арке"}},
    {RU_MASC,    {"алтарь", "алтаря", "алтарю", "алтарь", "алтарём", "алтаре"}},
    {RU_FEM,     {"клетка", "клетки", "клетке", "клетку", "клеткой", "клетке"}},
    {RU_MASC,    {"постамент", "постамента", "постаменту", "постамент", "постаментом", "постаменте"}},
    {RU_MASC,    {"гроб", "гроба", "гробу", "гроб", "гробом", "гробу"}},
    {RU_FEM,     {"ловушка", "ловушки", "ловушке", "ловушку", "ловушкой", "ловушке"}},
    {RU_FEM,     {"дыра", "дыры", "дыре", "дыру", "дырой", "дыре"}},
    {RU_FEM,     {"отдушина", "отдушины", "отдушине", "отдушину", "отдушиной", "отдушине"}},
    {RU_FEM,     {"плита", "плиты", "плите", "плиту", "плитой", "плите"}},
    {RU_MASC,    {"знак", "знака", "знаку", "знак", "знаком", "знаке"}},
    {RU_MASC,    {"сосуд", "сосуда", "сосуду", "сосуд", "сосудом", "сосуде"}},
    {RU_FEM,     {"вода", "воды", "воде", "воду", "водой", "воде"}},
    {RU_NEUT,    {"болото", "болота", "болоту", "болото", "болотом", "болоте"}},
    {RU_FEM,     {"пропасть", "пропасти", "пропасти", "пропасть", "пропастью", "пропасти"}},
    {RU_MASC,    {"край", "края", "краю", "край", "краем", "краю"}},
    {RU_FEM,     {"лава", "лавы", "лаве", "лаву", "лавой", "лаве"}},
    {RU_NEUT,    {"пятно", "пятна", "пятну", "пятно", "пятном", "пятне"}},
    {RU_FEM,     {"тень", "тени", "тени", "тень", "тенью", "тени"}},
    {RU_FEM,     {"сера", "серы", "сере", "серу", "серой", "сере"}},
    {RU_MASC,    {"мост", "моста", "мосту", "мост", "мостом", "мосту"}},
    {RU_FEM,     {"поросль", "поросли", "поросли", "поросль", "порослью", "поросли"}},
    {RU_MASC,    {"лишайник", "лишайника", "лишайнику", "лишайник", "лишайником", "лишайнике"}},
    {RU_NEUT,    {"сено", "сена", "сену", "сено", "сеном", "сене"}},
    {RU_FEM,     {"лужа", "лужи", "луже", "лужу", "лужей", "луже"}},
    {RU_MASC,    {"помёт", "помёта", "помёту", "помёт", "помётом", "помёте"}},
    {RU_FEM,     {"кучка", "кучки", "кучке", "кучку", "кучкой", "кучке"}},
    {RU_FEM,     {"груда", "груды", "груде", "груду", "грудой", "груде"}},
    {RU_NEUT,    {"стекло", "стекла", "стеклу", "стекло", "стеклом", "стекле"}},
    {RU_MASC,    {"налёт", "налёта", "налёту", "налёт", "налётом", "налёте"}},
    {RU_PLURAL,  {"угли", "углей", "углям", "угли", "углями", "углях"}},
    {RU_FEM,     {"сеть", "сети", "сети", "сеть", "сетью", "сети"}},
    {RU_PLURAL,  {"заросли", "зарослей", "зарослям", "заросли", "зарослями", "зарослях"}},
    {RU_MASC,    {"лес", "леса", "лесу", "лес", "лесом", "лесу"}},
    {RU_MASC,    {"кристалл", "кристалла", "кристаллу", "кристалл", "кристаллом", "кристалле"}},
    {RU_PLURAL,  {"кандалы", "кандалов", "кандалам", "кандалы", "кандалами", "кандалах"}},
    {RU_MASC,    {"свет", "света", "свету", "свет", "светом", "свете"}},
    {RU_NEUT,    {"сияние", "сияния", "сиянию", "сияние", "сиянием", "сиянии"}},
    {RU_PLURAL,  {"клубы", "клубов", "клубам", "клубы", "клубами", "клубах"}},
    {RU_NEUT,    {"облако", "облака", "облаку", "облако", "облаком", "облаке"}},
    {RU_MASC,    {"взрыв", "взрыва", "взрыву", "взрыв", "взрывом", "взрыве"}},
    {RU_FEM,     {"вспышка", "вспышки", "вспышке", "вспышку", "вспышкой", "вспышке"}},
    {RU_MASC,    {"стебель", "стебля", "стеблю", "стебель", "стеблем", "стебле"}},
    {RU_MASC,    {"стручок", "стручка", "стручку", "стручок", "стручком", "стручке"}},
    {RU_FEM,     {"подстилка", "подстилки", "подстилке", "подстилку", "подстилкой", "подстилке"}},
    {RU_PLURAL,  {"лозы", "лоз", "лозам", "лозы", "лозами", "лозах"}},
    {RU_MASC,    {"пучок", "пучка", "пучку", "пучок", "пучком", "пучке"}},
    {RU_PLURAL,  {"трубы", "труб", "трубам", "трубы", "трубами", "трубах"}},
    {RU_FEM,     {"яма", "ямы", "яме", "яму", "ямой", "яме"}},
    {RU_MASC,    {"камень", "камня", "камню", "камень", "камнем", "камне"}},
    {RU_MASC,    {"шар", "шара", "шару", "шар", "шаром", "шаре"}},
    {RU_FEM,     {"жаровня", "жаровни", "жаровне", "жаровню", "жаровней", "жаровне"}},
    {RU_MASC,    {"занавес", "занавеса", "занавесу", "занавес", "занавесом", "занавесе"}},
    {RU_MASC, {"предмет", "предмета", "предмету", "предмет", "предметом", "предмете"},
              {"предметы", "предметов", "предметам", "предметы", "предметами", "предметах"}},
    // weapons
    {RU_MASC, {"кинжал", "кинжала", "кинжалу", "кинжал", "кинжалом", "кинжале"},
              {"кинжалы", "кинжалов", "кинжалам", "кинжалы", "кинжалами", "кинжалах"}},
    {RU_MASC, {"меч", "меча", "мечу", "меч", "мечом", "мече"},
              {"мечи", "мечей", "мечам", "мечи", "мечами", "мечах"}},
    {RU_MASC, {"палаш", "палаша", "палашу", "палаш", "палашом", "палаше"},
              {"палаши", "палашей", "палашам", "палаши", "палашами", "палашах"}},
    {RU_MASC, {"кнут", "кнута", "кнуту", "кнут", "кнутом", "кнуте"},
              {"кнуты", "кнутов", "кнутам", "кнуты", "кнутами", "кнутах"}},
    {RU_FEM,  {"рапира", "рапиры", "рапире", "рапиру", "рапирой", "рапире"},
              {"рапиры", "рапир", "рапирам", "рапиры", "рапирами", "рапирах"}},
    {RU_MASC, {"цеп", "цепа", "цепу", "цеп", "цепом", "цепе"},
              {"цепы", "цепов", "цепам", "цепы", "цепами", "цепах"}},
    {RU_FEM,  {"булава", "булавы", "булаве", "булаву", "булавой", "булаве"},
              {"булавы", "булав", "булавам", "булавы", "булавами", "булавах"}},
    {RU_MASC, {"молот", "молота", "молоту", "молот", "молотом", "молоте"},
              {"молоты", "молотов", "молотам", "молоты", "молотами", "молотах"}},
    {RU_NEUT, {"копьё", "копья", "копью", "копьё", "копьём", "копье"},
              {"копья", "копий", "копьям", "копья", "копьями", "копьях"}},
    {RU_FEM,  {"пика", "пики", "пике", "пику", "пикой", "пике"},
              {"пики", "пик", "пикам", "пики", "пиками", "пиках"}},
    {RU_MASC, {"топор", "топора", "топору", "топор", "топором", "топоре"},
              {"топоры", "топоров", "топорам", "топоры", "топорами", "топорах"}},
    {RU_FEM,  {"секира", "секиры", "секире", "секиру", "секирой", "секире"},
              {"секиры", "секир", "секирам", "секиры", "секирами", "секирах"}},
    {RU_MASC, {"дротик", "дротика", "дротику", "дротик", "дротиком", "дротике"},
              {"дротики", "дротиков", "дротикам", "дротики", "дротиками", "дротиках"}},
    // armor
    {RU_MASC, {"доспех", "доспеха", "доспеху", "доспех", "доспехом", "доспехе"},
              {"доспехи", "доспехов", "доспехам", "доспехи", "доспехами", "доспехах"}},
    {RU_FEM,  {"кольчуга", "кольчуги", "кольчуге", "кольчугу", "кольчугой", "кольчуге"},
              {"кольчуги", "кольчуг", "кольчугам", "кольчуги", "кольчугами", "кольчугах"}},
};

static const ruItemNoun *ruFindItemNoun(const char *word, size_t len) {
    for (size_t i = 0; i < sizeof(itemNouns) / sizeof(itemNouns[0]); i++) {
        if (strlen(itemNouns[i].sg[RU_NOM]) == len && strncmp(itemNouns[i].sg[RU_NOM], word, len) == 0) {
            return &itemNouns[i];
        }
    }
    return NULL;
}

enum ruAdjType { ADJ_HARD, ADJ_VELAR, ADJ_SOFT, ADJ_SIB, ADJ_SIB_STRESSED };

// Endings by type, then masculine/feminine/neuter/plural, then case (inanimate accusative).
static const char *const adjEndings[5][4][RU_CASES] = {
    {{"ый", "ого", "ому", "ый", "ым", "ом"}, {"ая", "ой", "ой", "ую", "ой", "ой"},
     {"ое", "ого", "ому", "ое", "ым", "ом"}, {"ые", "ых", "ым", "ые", "ыми", "ых"}},
    {{"ий", "ого", "ому", "ий", "им", "ом"}, {"ая", "ой", "ой", "ую", "ой", "ой"},
     {"ое", "ого", "ому", "ое", "им", "ом"}, {"ие", "их", "им", "ие", "ими", "их"}},
    {{"ий", "его", "ему", "ий", "им", "ем"}, {"яя", "ей", "ей", "юю", "ей", "ей"},
     {"ее", "его", "ему", "ее", "им", "ем"}, {"ие", "их", "им", "ие", "ими", "их"}},
    {{"ий", "его", "ему", "ий", "им", "ем"}, {"ая", "ей", "ей", "ую", "ей", "ей"},
     {"ее", "его", "ему", "ее", "им", "ем"}, {"ие", "их", "им", "ие", "ими", "их"}},
    {{"ой", "ого", "ому", "ой", "им", "ом"}, {"ая", "ой", "ой", "ую", "ой", "ой"},
     {"ое", "ого", "ому", "ое", "им", "ом"}, {"ие", "их", "им", "ие", "ими", "их"}},
};

static boolean endsWith2(const char *word, size_t len, const char *ending) {
    return len > 2 && strncmp(word + len - 2, ending, 2) == 0;
}

static boolean isAdjective(const char *word, size_t len) {
    static const char *const endings[] = {"ый", "ий", "ой", "ая", "яя", "ое", "ее", "ые", "ие"};
    if (len > 4 && endsWith2(word, len, "ся")) {
        return isAdjective(word, len - 2); // participle: "светящийся"
    }
    for (int i = 0; i < 9; i++) {
        if (endsWith2(word, len, endings[i])) return true;
    }
    return false;
}

// Declines an adjective given in any nominative form ("красный", "боевая", "синее", "колючие", "светящийся").
static void ruAdjective(char *out, const char *word, size_t len, enum ruGender gender, boolean plural, enum ruCase c) {
    if (len > 4 && endsWith2(word, len, "ся")) {
        ruAdjective(out, word, len - 2, gender, plural, c);
        strcat(out, "ся");
        return;
    }
    const char last = word[len - 3];
    const boolean velar = (strchr("гкх", last) != NULL);
    const boolean sib = (strchr("жшчщ", last) != NULL);
    boolean stressed = false;
    enum ruAdjType type;
    if (endsWith2(word, len, "яя")
        || ((endsWith2(word, len, "ий") || endsWith2(word, len, "ее") || endsWith2(word, len, "ие")) && !velar && !sib)) {
        type = ADJ_SOFT;
    } else if (velar) {
        type = ADJ_VELAR;
        stressed = endsWith2(word, len, "ой");
    } else if (sib) {
        type = (endsWith2(word, len, "ой") || endsWith2(word, len, "ое")) ? ADJ_SIB_STRESSED : ADJ_SIB;
    } else {
        type = ADJ_HARD;
        stressed = endsWith2(word, len, "ой");
    }
    const int column = (plural || gender == RU_PLURAL) ? 3 : (int) gender;
    const char *ending = adjEndings[type][column][c];
    if (stressed && column == RU_MASC && (c == RU_NOM || c == RU_ACC)) {
        ending = "ой";
    }
    memcpy(out, word, len - 2);
    strcpy(out + len - 2, ending);
}

// Finds the head noun of a phrase: the first word that is not an adjective, or a listed noun.
static const ruItemNoun *ruHead(const char *phrase, const char **headStart, size_t *headLen) {
    const char *p = phrase;
    while (*p) {
        const char *end = strchr(p, ' ');
        size_t len = end ? (size_t) (end - p) : strlen(p);
        const ruItemNoun *noun = ruFindItemNoun(p, len);
        if (noun || !end || !isAdjective(p, len)) {
            *headStart = p;
            *headLen = len;
            return noun;
        }
        p = end + 1;
    }
    *headStart = p;
    *headLen = 0;
    return NULL;
}

enum ruGender ruPhraseGender(const char *phrase) {
    const char *head;
    size_t len;
    const ruItemNoun *noun = ruHead(phrase, &head, &len);
    return noun ? noun->gender : RU_MASC;
}

void ruCountForms(int quantity, boolean numeral, enum ruCase c, ruForms *f) {
    const int d = quantity % 10, k = quantity % 100;
    f->nounCase = f->adjCase = c;
    f->nounPlural = f->adjPlural = (quantity != 1);
    if (quantity == 1 || !numeral) {
        return;
    }
    if (d == 1 && k != 11) {
        f->nounPlural = f->adjPlural = false; // "21 дротик"
    } else if (c == RU_NOM || c == RU_ACC) {
        f->adjCase = RU_GEN;
        f->adjPlural = true;
        f->nounCase = RU_GEN;
        f->nounPlural = !(d >= 2 && d <= 4 && (k < 12 || k > 14)); // "3 дротика", "5 дротиков"
    }
}

void ruPhrase(char *out, const char *adjPrefix, const char *adj, const char *adjSuffix,
              const char *phrase, const ruForms *f) {
    const char *head;
    size_t headLen;
    const ruItemNoun *noun = ruHead(phrase, &head, &headLen);
    const enum ruGender gender = noun ? noun->gender : RU_MASC;
    out[0] = '\0';
    if (adj && adj[0]) {
        strcat(out, adjPrefix);
        ruAdjective(out + strlen(out), adj, strlen(adj), gender, f->adjPlural, f->adjCase);
        strcat(out, adjSuffix);
        strcat(out, " ");
    }
    for (const char *p = phrase; p < head; ) { // adjectives in front of the head noun
        const char *end = strchr(p, ' ');
        ruAdjective(out + strlen(out), p, (size_t) (end - p), gender, f->adjPlural, f->adjCase);
        strcat(out, " ");
        p = end + 1;
    }
    if (noun) {
        strcat(out, (f->nounPlural && noun->pl[0] ? noun->pl : noun->sg)[f->nounCase]);
    } else {
        strncat(out, head, headLen);
    }
    strcat(out, head + headLen); // the words after the head stay as they are
}

const char *ruYourForm(enum ruGender gender, boolean plural, enum ruCase c) {
    static const char *const forms[4][RU_CASES] = {
        {"твой", "твоего", "твоему", "твой", "твоим", "твоём"},
        {"твоя", "твоей", "твоей", "твою", "твоей", "твоей"},
        {"твоё", "твоего", "твоему", "твоё", "твоим", "твоём"},
        {"твои", "твоих", "твоим", "твои", "твоими", "твоих"},
    };
    return forms[plural ? 3 : gender][c];
}

const char *ruOwnForm(enum ruGender gender, boolean plural, enum ruCase c) {
    static const char *const forms[4][RU_CASES] = {
        {"свой", "своего", "своему", "свой", "своим", "своём"},
        {"своя", "своей", "своей", "свою", "своей", "своей"},
        {"своё", "своего", "своему", "своё", "своим", "своём"},
        {"свои", "своих", "своим", "свои", "своими", "своих"},
    };
    return forms[plural ? 3 : gender][c];
}

void ruPhraseCase(char *out, const char *phrase, enum ruCase c) {
    ruForms f;
    ruCountForms(1, false, c, &f);
    ruPhrase(out, "", NULL, "", phrase, &f);
}

// "<prep> <phrase in case c>", with "во" before "в + consonant" ("во вспышке огня").
void ruPrepPhrase(char *out, const char *prep, const char *phrase, enum ruCase c) {
    char declined[COLS * 3];
    ruPhraseCase(declined, phrase, c);
    const boolean vo = !strcmp(prep, "в") && (declined[0] == 'в' || declined[0] == 'В')
        && declined[1] && !strchr("аеёиоуыэюяАЕЁИОУЫЭЮЯ", declined[1]);
    sprintf(out, "%s%s %s", prep, vo ? "о" : "", declined);
}

// "в" or "на" for being at a terrain: tiles you stand in, and hollow places, take "в".
const char *ruTerrainPrep(const char *description, boolean standsIn) {
    static const char *const hollow[] = {"тень", "пустота", "яма", "заросли", "лес"};
    if (standsIn) {
        return "в";
    }
    for (int i = 0; i < 5; i++) {
        if (strstr(description, hollow[i])) return "в";
    }
    return "на";
}

const char *ruPluralWord(int n, const char *one, const char *few, const char *many) {
    const int d = n % 10, k = n % 100;
    if (d == 1 && k != 11) return one;
    if (d >= 2 && d <= 4 && (k < 12 || k > 14)) return few;
    return many;
}
