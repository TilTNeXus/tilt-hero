#pragma once

#include "program.h"

typedef struct chartData {
    int ticks;
    int type;
    int value1;
    int value2;
    int noteType;
    int hit;
} chartData;

typedef struct chartMetadata {
    char name[64];
    char artist[64];
    char charter[64];
    char album[64];
    char genre[64];
    char year[8];
    int resolution;
    int eventCount;
} chartMetadata;

enum chartDataType {
    CHART_TYPE_NOP = 0,
    CHART_TYPE_TIMESIG = 1,
    CHART_TYPE_TEMPO = 2,
    CHART_TYPE_NOTE = 3
};
enum chartNoteType {
    CHART_NOTE_STRUM = 0,
    CHART_NOTE_HOPO = 1,
    CHART_NOTE_TAP = 2
};

enum chartNoteHit {
    CHART_HIT_NONE = 0,
    CHART_HIT_HIT = 1,
    CHART_HIT_MISS = 2,
    CHART_HIT_SUSTAINING = 3
};

enum chartDifficulty {
    CHART_DIFF_EASY = 0,
    CHART_DIFF_MEDIUM = 1,
    CHART_DIFF_HARD = 2,
    CHART_DIFF_EXPERT = 3
};

chartMetadata loadChartMetadata(const char *path);
chartData *loadChart(chartMetadata *meta, int difficulty, char *path);

extern chartData *activeSongChart;
extern chartMetadata activeSongMeta;
extern float highwayPos;
extern float highwaySpeed;
extern int songProgressTicks;
extern float songProgressTime;
extern int currentTempo;
extern float hyperspeed;
extern int noteQueue[MAX_NOTES_LOADED*2];
extern float noteOffsetQueue[MAX_NOTES_LOADED*2];
extern int openNoteQueue[MAX_NOTES_LOADED];
extern float openNoteOffsetQueue[MAX_NOTES_LOADED*2];
extern bool isPlaying;
void restartChart(chartData *ch, chartMetadata meta, unsigned int songSource);
float timeFromTicks(chartData *ch, chartMetadata meta, int ticks);
void advanceNoteQueue(chartData *ch, chartMetadata meta);
void drawNotes(modelinfo mdl, int shader);
void drawOpenNotes(modelinfo mdl, int shader);
void drawStrikeline(modelinfo mdl, int shader);
void drawScore(modelinfo mdl, int shader);
void drawStreak(modelinfo mdl, int shader);