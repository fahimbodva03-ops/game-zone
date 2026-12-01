/* ===================================================
   GAME ZONE - C Backend (3 games in one program)
   1) Number Guessing  2) Rock Paper Scissors  3) C Quiz

   Syllabus topics used: struct, array of struct, functions,
   switch, if...else, while/for loops, strcmp, #define,
   pass by reference (pointers)

   Every command from the browser is ONE line of input and
   this program answers with exactly ONE line of output.
   =================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BANK_SIZE 10
#define QUIZ_LEN 5
#define WIN_TARGET 5

/* ---------- data ---------- */

struct Stats            /* shared scoreboard for all games */
{
    int totalScore;
    int wins;
    int played;
    int bestScore;
};

struct Game             /* Number Guessing */
{
    int secret, min, max;
    int maxAttempts, attempts;
    int level, active;
};

struct Rps              /* Rock Paper Scissors match */
{
    int pWins, cWins, draws, streak;
};

struct Question         /* one quiz question */
{
    char text[90];
    char opt[4][40];
    int correct;        /* 1 to 4 */
};

struct Quiz             /* running quiz */
{
    int order[QUIZ_LEN];
    int current, answered, active;
    int correctCount, score, streak;
};

struct Question bank[BANK_SIZE] =
{
    {"Who developed the C programming language?",
     {"James Gosling", "Bjarne Stroustrup", "Dennis Ritchie", "Guido van Rossum"}, 3},
    {"Which symbol is used for preprocessor directives?",
     {"$", "#", "@", "&"}, 2},
    {"What is the extension of a C source file?",
     {".exe", ".obj", ".txt", ".c"}, 4},
    {"Which loop always executes at least once?",
     {"for", "do...while", "while", "nested if"}, 2},
    {"Which statement stops a loop immediately?",
     {"continue", "goto", "break", "stop"}, 3},
    {"What is the range of a 16-bit signed int?",
     {"0 to 65535", "-32768 to 32767", "-128 to 127", "-65536 to 65535"}, 2},
    {"What does 9 % 2 give in C?",
     {"4", "4.5", "1", "0"}, 3},
    {"Which header file contains strlen()?",
     {"stdio.h", "math.h", "conio.h", "string.h"}, 4},
    {"Which of these is a valid variable name?",
     {"2marks", "total_marks", "int", "my marks"}, 2},
    {"What does the default case of switch do?",
     {"Runs when no case matches", "Stops the program", "Repeats the loop", "Declares a variable"}, 1}
};

/* ---------- common helpers ---------- */

int readNumber(int *v)
{
    if (scanf("%d", v) == 1)
        return 1;
    scanf("%*s");       /* throw away the bad word */
    return 0;
}

void addBest(struct Stats *s, int points)
{
    if (points > s->bestScore)
        s->bestScore = points;
}

/* ---------- GAME 1: Number Guessing ---------- */

void setLevel(struct Game *g, int level)
{
    g->level = level;

    switch (level)
    {
        case 1:
            g->min = 1;  g->max = 20;  g->maxAttempts = 6;
            break;
        case 2:
            g->min = 1;  g->max = 50;  g->maxAttempts = 7;
            break;
        case 3:
            g->min = 1;  g->max = 100; g->maxAttempts = 8;
            break;
        default:
            g->level = 1;
            g->min = 1;  g->max = 20;  g->maxAttempts = 6;
    }
}

void startGame(struct Game *g, int level)
{
    setLevel(g, level);
    g->secret = rand() % (g->max - g->min + 1) + g->min;
    g->attempts = 0;
    g->active = 1;

    printf("START|%d|%d|%d|%d\n", g->level, g->min, g->max, g->maxAttempts);
}

/* 0 = cold ... 3 = burning */
int getHeat(int diff, int range)
{
    if (diff * 10 <= range)
        return 3;
    else if (diff * 4 <= range)
        return 2;
    else if (diff * 2 <= range)
        return 1;
    else
        return 0;
}

void checkGuess(struct Game *g, struct Stats *s, int guess)
{
    int left, points, diff, heat;

    if (g->active == 0)
    {
        printf("INVALID|NOGAME\n");
        return;
    }
    if (guess < g->min || guess > g->max)
    {
        printf("INVALID|RANGE|%d|%d\n", g->min, g->max);
        return;
    }

    g->attempts++;
    left = g->maxAttempts - g->attempts;

    if (guess == g->secret)
    {
        points = (left + 1) * 100 * g->level;
        s->totalScore += points;
        s->wins++;
        s->played++;
        addBest(s, points);
        g->active = 0;

        printf("WIN|%d|%d|%d|%d|%d|%d\n", g->attempts, points,
               s->totalScore, s->wins, s->played, s->bestScore);
    }
    else if (left == 0)
    {
        s->played++;
        g->active = 0;

        printf("LOSE|%d|%d|%d|%d|%d\n", g->secret,
               s->totalScore, s->wins, s->played, s->bestScore);
    }
    else
    {
        diff = guess - g->secret;
        if (diff < 0)
            diff = -diff;
        heat = getHeat(diff, g->max - g->min + 1);

        if (guess < g->secret)
            printf("WRONG|LOW|%d|%d|%d\n", left, g->attempts, heat);
        else
            printf("WRONG|HIGH|%d|%d|%d\n", left, g->attempts, heat);
    }
}

void handleGuess(struct Game *g, struct Stats *s)
{
    char sub[20];
    int value;

    if (scanf("%19s", sub) != 1)
    {
        printf("INVALID|UNKNOWN\n");
        return;
    }

    if (strcmp(sub, "START") == 0)
    {
        if (!readNumber(&value) || value < 1 || value > 3)
            printf("INVALID|LEVEL\n");
        else
            startGame(g, value);
    }
    else if (strcmp(sub, "TRY") == 0)
    {
        if (!readNumber(&value))
            printf("INVALID|NUMBER\n");
        else
            checkGuess(g, s, value);
    }
    else
        printf("INVALID|UNKNOWN\n");
}

/* ---------- GAME 2: Rock Paper Scissors (1 rock, 2 paper, 3 scissors) ---------- */

void resetRps(struct Rps *r)
{
    r->pWins = 0;
    r->cWins = 0;
    r->draws = 0;
    r->streak = 0;
}

void rpsPlay(struct Rps *r, struct Stats *s, int player)
{
    int cpu, points = 0, matchOver = 0;
    char *result;

    if (player < 1 || player > 3)
    {
        printf("INVALID|CHOICE\n");
        return;
    }

    cpu = rand() % 3 + 1;

    if (player == cpu)
    {
        result = "DRAW";
        r->draws++;
    }
    else if ((player == 1 && cpu == 3) ||
             (player == 2 && cpu == 1) ||
             (player == 3 && cpu == 2))
    {
        result = "WIN";
        r->pWins++;
        r->streak++;
        points = 10 + (r->streak - 1) * 5;      /* streak bonus */
    }
    else
    {
        result = "LOSE";
        r->cWins++;
        r->streak = 0;
    }

    if (r->pWins == WIN_TARGET)
    {
        matchOver = 1;
        points += 50;                            /* match bonus */
        s->wins++;
        s->played++;
    }
    else if (r->cWins == WIN_TARGET)
    {
        matchOver = 2;
        s->played++;
    }

    s->totalScore += points;
    addBest(s, points);

    printf("RPS|%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d\n", result, cpu, points,
           r->streak, r->pWins, r->cWins, r->draws, matchOver,
           s->totalScore, s->wins, s->played, s->bestScore);

    if (matchOver != 0)
        resetRps(r);
}

void handleRps(struct Rps *r, struct Stats *s)
{
    char sub[20];
    int value;

    if (scanf("%19s", sub) != 1)
    {
        printf("INVALID|UNKNOWN\n");
        return;
    }

    if (strcmp(sub, "PLAY") == 0)
    {
        if (!readNumber(&value))
            printf("INVALID|CHOICE\n");
        else
            rpsPlay(r, s, value);
    }
    else if (strcmp(sub, "RESET") == 0)
    {
        resetRps(r);
        printf("RPS|RESET\n");
    }
    else
        printf("INVALID|UNKNOWN\n");
}

/* ---------- GAME 3: C Quiz ---------- */

void sendQuestion(struct Quiz *q)
{
    struct Question *k = &bank[q->order[q->current]];

    printf("QUESTION|%d|%d|%s|%s|%s|%s|%s\n", q->current + 1, QUIZ_LEN,
           k->text, k->opt[0], k->opt[1], k->opt[2], k->opt[3]);
}

void quizStart(struct Quiz *q)
{
    int idx[BANK_SIZE], i, j, temp;

    for (i = 0; i < BANK_SIZE; i++)
        idx[i] = i;

    /* shuffle: pick QUIZ_LEN different questions */
    for (i = 0; i < QUIZ_LEN; i++)
    {
        j = i + rand() % (BANK_SIZE - i);
        temp = idx[i];
        idx[i] = idx[j];
        idx[j] = temp;
        q->order[i] = idx[i];
    }

    q->current = 0;
    q->answered = 0;
    q->active = 1;
    q->correctCount = 0;
    q->score = 0;
    q->streak = 0;

    sendQuestion(q);
}

void quizAnswer(struct Quiz *q, struct Stats *s, int choice)
{
    int right, points = 0;
    char *result;

    if (q->active == 0 || q->answered == 1)
    {
        printf("INVALID|NOQUESTION\n");
        return;
    }
    if (choice < 1 || choice > 4)
    {
        printf("INVALID|CHOICE\n");
        return;
    }

    q->answered = 1;
    right = bank[q->order[q->current]].correct;

    if (choice == right)
    {
        result = "CORRECT";
        points = 100 + 20 * q->streak;           /* streak bonus */
        q->streak++;
        q->correctCount++;
        q->score += points;
        s->totalScore += points;
        addBest(s, points);
    }
    else
    {
        result = "WRONG";
        q->streak = 0;
    }

    printf("ANSWER|%s|%d|%d|%d|%d|%d|%d|%d|%d\n", result, right, points,
           q->score, q->streak, s->totalScore, s->wins, s->played, s->bestScore);
}

void quizNext(struct Quiz *q, struct Stats *s)
{
    if (q->active == 0 || q->answered == 0)
    {
        printf("INVALID|NOQUESTION\n");
        return;
    }

    q->current++;
    q->answered = 0;

    if (q->current < QUIZ_LEN)
        sendQuestion(q);
    else
    {
        q->active = 0;
        s->played++;
        if (q->correctCount >= 3)
            s->wins++;

        printf("QUIZEND|%d|%d|%d|%d|%d|%d|%d\n", q->correctCount, QUIZ_LEN, q->score,
               s->totalScore, s->wins, s->played, s->bestScore);
    }
}

void handleQuiz(struct Quiz *q, struct Stats *s)
{
    char sub[20];
    int value;

    if (scanf("%19s", sub) != 1)
    {
        printf("INVALID|UNKNOWN\n");
        return;
    }

    if (strcmp(sub, "START") == 0)
        quizStart(q);
    else if (strcmp(sub, "ANSWER") == 0)
    {
        if (!readNumber(&value))
            printf("INVALID|CHOICE\n");
        else
            quizAnswer(q, s, value);
    }
    else if (strcmp(sub, "NEXT") == 0)
        quizNext(q, s);
    else
        printf("INVALID|UNKNOWN\n");
}

/* ---------- main: read one command, give one answer ---------- */

/* the whole state of the program (kept between commands) */
struct Game g = {0, 1, 20, 6, 0, 1, 0};
struct Stats s = {0, 0, 0, 0};
struct Rps r = {0, 0, 0, 0};
struct Quiz q = {{0, 0, 0, 0, 0}, 0, 0, 0, 0, 0, 0};

/* read ONE command and print ONE answer. returns 0 when finished */
int runCommand()
{
    char cmd[20];
    static int seeded = 0;

    if (seeded == 0)
    {
        srand((unsigned)time(NULL));
        seeded = 1;
    }

#ifdef __wasm__
    clearerr(stdin);    /* browser version: new input arrives every time */
#endif

    if (scanf("%19s", cmd) != 1)
        return 0;

    if (strcmp(cmd, "GUESS") == 0)
        handleGuess(&g, &s);
    else if (strcmp(cmd, "RPS") == 0)
        handleRps(&r, &s);
    else if (strcmp(cmd, "QUIZ") == 0)
        handleQuiz(&q, &s);
    else if (strcmp(cmd, "STATS") == 0)
        printf("STATS|%d|%d|%d|%d\n", s.totalScore, s.wins, s.played, s.bestScore);
    else if (strcmp(cmd, "QUIT") == 0)
        return 0;
    else
        printf("INVALID|UNKNOWN\n");

    fflush(stdout);     /* send the answer out now */
    return 1;
}

int main()
{
    while (runCommand() == 1)
        ;

    return 0;
}
