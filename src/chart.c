#include "chart.h"

chartData *activeSongChart;
chartMetadata activeSongMeta;
float highwayPos = 0.0;
int currentTempo;
float hyperspeed = 2.0;
int noteQueue[MAX_NOTES_LOADED*2];
float noteOffsetQueue[MAX_NOTES_LOADED*2];
int openNoteQueue[MAX_NOTES_LOADED];
float openNoteOffsetQueue[MAX_NOTES_LOADED*2];
bool isPlaying = 1;
keystate *keyNoteNumber[5] = {&keys.green, &keys.red, &keys.yellow, &keys.blue, &keys.orange};

chartMetadata loadChartMetadata(const char *path) {
    FILE *chartFile;
    chartFile = fopen(path, "r");
    if (!chartFile) {
        printf("%s not found", path);
    }
    char currentLine[128];
    chartMetadata meta;

    strncpy(meta.name, "", 4);
    strncpy(meta.artist, "", 4);
    strncpy(meta.charter, "", 4);
    strncpy(meta.album, "", 4);
    strncpy(meta.genre, "", 4);
    strncpy(meta.year, "", 4);
    meta.resolution = 192;
    meta.eventCount = 0;

    while (fgets(currentLine, 128, chartFile)) {
        int length = strlen(currentLine);
        char *location = strstr(currentLine, "Name = ");
        if (location != NULL) {
            strncpy(meta.name, currentLine+10, 63);
            meta.name[length-13] = '\0';
            continue;
        }
        location = strstr(currentLine, "Artist = ");
        if (location != NULL) {
            strncpy(meta.artist, currentLine+12, 63);
            meta.artist[length-15] = '\0';
            continue;
        }
        location = strstr(currentLine, "Charter = ");
        if (location != NULL) {
            strncpy(meta.charter, currentLine+13, 63);
            meta.charter[length-16] = '\0';
            continue;
        }
        location = strstr(currentLine, "Album = ");
        if (location != NULL) {
            strncpy(meta.album, currentLine+11, 63);
            meta.album[length-14] = '\0';
            continue;
        }
        location = strstr(currentLine, "Genre = ");
        if (location != NULL) {
            strncpy(meta.genre, currentLine+11, 63);
            meta.genre[length-14] = '\0';
            continue;
        }
        location = strstr(currentLine, "Year = ");
        if (location != NULL) {
            strncpy(meta.year, currentLine+12, 7);
            meta.year[length-15] = '\0';
            continue;
        }
        location = strstr(currentLine, "Resolution = ");
        if (location != NULL) {
            meta.resolution = atoi(currentLine + 15);
            continue;
        }
    }
    fclose(chartFile);
    return meta;
}

chartData *loadChart(chartMetadata *meta, int difficulty, char *path) {

    char chartFullPath[128];
    snprintf(chartFullPath, 127, "%s%s", basePath, path);

    *meta = loadChartMetadata(chartFullPath);

    int HOPOthreshold = (float)65/192 * meta->resolution;
    FILE *chartFile;
    chartFile = fopen(chartFullPath, "r");
    if (!chartFile) {
        printf("%s not found", path);
    }
    int chartMaxLength = 64;
    chartData *chart = malloc(chartMaxLength * sizeof(chartData));
    int chartCurrentLength = 0;
    char currentLine[128];
    int section = 0;

    while (fgets(currentLine, 128, chartFile)) {
        char *token = strtok(currentLine, " ");
        bool isEvent = 0;
        int tokenIndex = 0;
        int ticks, type, value1, value2;
        ticks = type = value1 = value2 = 0;
        // section 0 = song info
        // section 1 = time signature
        // section 2 = correct difficulty
        // section 3 = everything else
        if (strstr(token, "[SyncTrack]")) section = 1;
        else if (strstr(token, "[Events]")) section = 3;
        else if (difficulty == CHART_DIFF_EXPERT && strstr(token, "[ExpertSingle]")) section = 2;
        else if (difficulty == CHART_DIFF_HARD && strstr(token, "[HardSingle]")) section = 2;
        else if (difficulty == CHART_DIFF_MEDIUM && strstr(token, "[MediumSingle]")) section = 2;
        else if (difficulty == CHART_DIFF_EASY && strstr(token, "[EasySingle]")) section = 2;
        else if (section == 2 && strstr(token, "[")) section = 3;
        while (token != NULL) {
            for (char *ptr = token; *ptr != '\0' && !isEvent; ptr++) {
                if (isdigit(*ptr)) isEvent = 1;
                else {
                    isEvent = 0;
                    break;
                }
            }
            if (section < 3 && isEvent) {
                if (tokenIndex == 0) {
                    ticks = atoi(token);
                } else if (tokenIndex == 2) {
                    if (strcmp(token, "TS") == 0) type = CHART_TYPE_TIMESIG;
                    else if (strcmp(token, "B") == 0) type = CHART_TYPE_TEMPO;
                    else if (strcmp(token, "N") == 0) type = CHART_TYPE_NOTE;
                } else if (tokenIndex == 3) {
                    value1 = atoi(token);
                } else if (tokenIndex == 4) {
                    value2 = atoi(token);
                }

            }
            token = strtok(NULL, " ");
            tokenIndex++;
        }

        if (section < 3 && isEvent) {
            chart[chartCurrentLength].ticks = ticks;
            chart[chartCurrentLength].type = type;
            chart[chartCurrentLength].value1 = value1;
            chart[chartCurrentLength].value2 = value2;
            chart[chartCurrentLength].hit = 0;
            chart[chartCurrentLength].noteType = 0;

            // HOPOs: if the previous note is less than HOPOthreshold away, not the same lane,
            // not a chord, turn it into HOPO
            if (chartCurrentLength > 0) {
                chartData previousNote = chart[chartCurrentLength - 1];
                if (previousNote.type == CHART_TYPE_NOTE && previousNote.ticks != ticks) {
                    if (ticks - previousNote.ticks <= HOPOthreshold && previousNote.value1 != value1) {
                        chart[chartCurrentLength].noteType = CHART_NOTE_HOPO;
                    }
                }
            }
            if (type == CHART_TYPE_NOTE && (value1 == 5 || value1 == 6)) {
                int i = chartCurrentLength - 1;
                while (i >= 0 && chart[i].ticks == ticks) {
                    if (value1 == 5) { // forcing
                        chart[i].noteType = !chart[i].noteType;
                    } else { // tap notes
                        chart[i].noteType = CHART_NOTE_TAP;
                    }
                    i--;
                }
                continue;
            }
            chartCurrentLength++;
        }
        if (chartCurrentLength == chartMaxLength - 1) {
            chartMaxLength *= 2;
            chartData *tmp = realloc(chart, chartMaxLength * sizeof(chartData));
            chart = tmp;
        }
    }
    for (int i = chartCurrentLength; i < chartMaxLength; i++) {
        chart[i].ticks = CHART_TYPE_NOP;
        chart[i].type = CHART_TYPE_NOP;
        chart[i].value1 = CHART_TYPE_NOP;
        chart[i].value2 = CHART_TYPE_NOP;
        chart[i].hit = 0;
    }
    meta->eventCount = chartCurrentLength;

    fclose(chartFile);
    return chart;
}

void restartChart(chartData *ch, chartMetadata meta, unsigned int songSource) {
    alSourceRewind(songSource);
    alSourcePlay(songSource);
    songProgressTime = 0.0;
    isPlaying = 1;
    score = 0.0;
    multiplier = 1;
    streak = 0;
    for (int i = 0; i < meta.eventCount; i++) {
        ch[i].hit = CHART_HIT_NONE;
    }
    for (int i = 0; i < 64; i++) {
        inputQueue[i].songTime = 0.0;
    }
}

float timeFromTicks(chartData *ch, chartMetadata meta, int ticks) {
    int previousTempoTicks = 0;
    int previousTempoValue = 0;
    float timeSum = 0.0;
    for (int i = 0; i < meta.eventCount; i++) {
        if (ch[i].type == CHART_TYPE_TEMPO) {
            if (ticks > ch[i].ticks && ch[i+1].type == CHART_TYPE_NOTE) {
                timeSum += (float)(ticks - ch[i].ticks) / meta.resolution * 60 * 1000 / ch[i].value1;
            }
            if (ticks >= ch[i].ticks && previousTempoValue) {
                timeSum += (float)(ch[i].ticks - previousTempoTicks) / meta.resolution * 60 * 1000 / previousTempoValue;
            } else if (ticks < ch[i].ticks && previousTempoValue) {
                timeSum += (float)(ticks - previousTempoTicks) / meta.resolution * 60 * 1000 / previousTempoValue;
                break;
            }
            previousTempoTicks = ch[i].ticks;
            previousTempoValue = ch[i].value1;
        }
        if (ch[i].type == CHART_TYPE_NOTE) break;
    }
    return timeSum;
}

void advanceNoteQueue(chartData *ch, chartMetadata meta) {
    int notesAdded = 0;
    bool hasStreakIncreased = 0;

    for (int i = 0; i < MAX_NOTES_LOADED; i++) {
        noteQueue[2*i] = noteQueue[2*i+1] = 0;
        noteOffsetQueue[2*i] = noteOffsetQueue[2*i+1] = 0.0;
        openNoteQueue[i] = 0;
        openNoteOffsetQueue[2*i] = openNoteOffsetQueue[2*i+1] = 0.0;
    }

    for (int i = 0; i < meta.eventCount && notesAdded < MAX_NOTES_LOADED; i++) {
        if (ch[i].type == CHART_TYPE_NOTE) {
            if (ch[i].hit == CHART_HIT_HIT || ch[i].hit == CHART_HIT_MISS || timeFromTicks(ch, meta, ch[i].ticks + ch[i].value2) < songProgressTime - 1.0) {
                continue;
            }

            float noteTimeStart = timeFromTicks(ch, meta, ch[i].ticks);
            float notePosStart = hyperspeed*(noteTimeStart - songProgressTime) + strikelinePos;
            float noteTimeEnd = timeFromTicks(ch, meta, ch[i].ticks + ch[i].value2);
            float notePosEnd = hyperspeed*(noteTimeEnd - songProgressTime) + strikelinePos;
            //printf("%d\ttick %d\tfret %d\ttype %d\n", i, ch[i].ticks, ch[i].value1, ch[i].type);
            if (ch[i].value1 != 7) {
                noteQueue[2*notesAdded] = ch[i].value1;
                noteQueue[2*notesAdded+1] = ch[i].noteType;
                noteOffsetQueue[2*notesAdded] = notePosStart;
                noteOffsetQueue[2*notesAdded+1] = notePosEnd;
            } else {
                openNoteQueue[notesAdded] = ch[i].noteType;
                openNoteOffsetQueue[2*notesAdded] = notePosStart;
                openNoteOffsetQueue[2*notesAdded+1] = notePosEnd;
            }
            int noteValue = ch[i].value1;
            keystate *correctInput = &keys.down;
            bool registerHit = 0;
            float timePressed = 0.0;
            if (noteValue < 6) correctInput = keyNoteNumber[noteValue];
            for (int j = 0; j < 64; j++) {
                timePressed = inputQueue[j].songTime;
                keystate *keyPressed = inputQueue[j].key;
                
                if (ch[i].hit == CHART_HIT_NONE && timePressed != 0.0 && fabs(timePressed - noteTimeStart) < hitWindow) {
                    if ((keyPressed == &keys.down || keyPressed == &keys.up) && noteValue < 6 && correctInput->held) {
                        registerHit = 1;
                        for (int k = noteValue+1; k < 5; k++) {
                            if (keyNoteNumber[k]->held && ((ch[i+1].value1 != k && ch[i+2].value1 != k && ch[i+3].value1 != k && ch[i+4].value1 != k) || (ch[i].ticks != ch[i+1].ticks && ch[i].ticks != ch[i+2].ticks && ch[i].ticks != ch[i+3].ticks && ch[i].ticks != ch[i+4].ticks))) {
                                registerHit = 0;
                                break;
                            }
                        }
                        break;
                    } else if (ch[i].noteType == CHART_NOTE_STRUM && (keyPressed == &keys.down || keyPressed == &keys.up) && noteValue == 7 && !keys.green.held && !keys.red.held && !keys.yellow.held && !keys.blue.held && !keys.orange.held) {
                        registerHit = 1;
                        break;
                    } else if (streak && ch[i].noteType == CHART_NOTE_HOPO && correctInput->held) {
                        registerHit = 1;
                        break;
                    } else if (ch[i].noteType == CHART_NOTE_TAP && correctInput->held) {
                        registerHit = 1;
                        break;
                    }
                }
            }
            if (ch[i].hit == CHART_HIT_SUSTAINING) {
                score += (float)multiplier * 25.0 * ch[i].value2 / meta.resolution * deltaTime / (noteTimeEnd - noteTimeStart);
                if (noteTimeEnd < songProgressTime || correctInput->up) ch[i].hit = CHART_HIT_HIT;
            }
            if (registerHit && !ch[i].value2) {
                ch[i].hit = CHART_HIT_HIT;
                if (!hasStreakIncreased) streak++;
                hasStreakIncreased = 1;
                if (streak == 10) multiplier = 2;
                else if (streak == 20) multiplier = 3;
                else if (streak == 30) multiplier = 4;
                score += multiplier * 50;
                //printf("%d: %f\t%d\t%dx\n", ch[i].ticks, score, streak, multiplier);
                hitStrumThisFrame = 1;
            } else if (registerHit && ch[i].value2) {
                ch[i].hit = CHART_HIT_SUSTAINING;
                if (!hasStreakIncreased) streak++;
                hasStreakIncreased = 1;
                if (streak == 10) multiplier = 2;
                else if (streak == 20) multiplier = 3;
                else if (streak == 30) multiplier = 4;
                score += (float)multiplier * (50 + 25.0 * ch[i].value2 / meta.resolution * (timePressed - noteTimeStart) / (noteTimeEnd - noteTimeStart));
                //printf("%d: %f\t%d\t%dx\n", ch[i].ticks, score, streak, multiplier);
                hitStrumThisFrame = 1;
            } else if (ch[i].hit == CHART_HIT_NONE && songProgressTime - noteTimeStart > hitWindow) {
                streak = 0;
                multiplier = 1;
                ch[i].hit = CHART_HIT_MISS;
                //printf("broke streak\n");
                //printf("%d: %f\t%d\t%dx\n", ch[i].ticks, score, streak, multiplier);
            }
            notesAdded++;
        }
    }
}

void drawNotes(modelinfo mdl, int shader) {
    glUseProgram(shader);

    mat4f_init(model);
    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, projection);
    glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, model);
    glUniform3fv(glGetUniformLocation(shader, "lightPos"), 1, lightPos);
    glUniform3fv(glGetUniformLocation(shader, "viewPos"), 1, cameraPos);
    glUniform2iv(glGetUniformLocation(shader, "notes"), MAX_NOTES_LOADED, noteQueue);
    glUniform2fv(glGetUniformLocation(shader, "offsets"), MAX_NOTES_LOADED, noteOffsetQueue);
    glUniform1f(glGetUniformLocation(shader, "ticks"), ticks*isPlaying);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mdl.texture.tex);
    glBindVertexArray(mdl.vao);
    glDrawElementsInstanced(GL_TRIANGLES, mdl.size, GL_UNSIGNED_SHORT, 0, MAX_NOTES_LOADED);
}

void drawOpenNotes(modelinfo mdl, int shader) {
    glUseProgram(shader);

    mat4f_init(model);
    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, projection);
    glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, model);
    glUniform3fv(glGetUniformLocation(shader, "lightPos"), 1, lightPos);
    glUniform3fv(glGetUniformLocation(shader, "viewPos"), 1, cameraPos);
    glUniform1iv(glGetUniformLocation(shader, "notes"), MAX_NOTES_LOADED, openNoteQueue);
    glUniform2fv(glGetUniformLocation(shader, "offsets"), MAX_NOTES_LOADED, openNoteOffsetQueue);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mdl.texture.tex);
    glBindVertexArray(mdl.vao);
    glDrawElementsInstanced(GL_TRIANGLES, mdl.size, GL_UNSIGNED_SHORT, 0, MAX_NOTES_LOADED);
}

void drawStrikeline(modelinfo mdl, int shader) {
    glUseProgram(shader);

    mat4f_init(model);
    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, projection);
    glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, model);
    glUniform3fv(glGetUniformLocation(shader, "lightPos"), 1, lightPos);
    glUniform3fv(glGetUniformLocation(shader, "viewPos"), 1, cameraPos);
    glUniform1iv(glGetUniformLocation(shader, "buttonStates"), 5, buttonStates);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mdl.texture.tex);
    glBindVertexArray(mdl.vao);
    glDrawElementsInstanced(GL_TRIANGLES, mdl.size, GL_UNSIGNED_SHORT, 0, 5);
}

void drawScore(modelinfo mdl, int shader) {
    
    char scoreString[10];
    snprintf(scoreString, 9, "%d", (int)score);
    int scoreLength = strlen(scoreString);
    int scoreDigits[8];
    for (int i = 0; i < 8; i++) {
        scoreDigits[i] = ((int)score / (int)pow(10, i)) % 10;
        if (i > scoreLength - 1) scoreDigits[i] = 10;
    }
    glUseProgram(shader);

    mat4f_init(model);
    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, projection);
    glUniform1iv(glGetUniformLocation(shader, "scoreDigits"), 8, scoreDigits);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mdl.texture.tex);
    glBindVertexArray(mdl.vao);
    glDrawElementsInstanced(GL_TRIANGLES, mdl.size, GL_UNSIGNED_SHORT, 0, 8);
}

void drawStreak(modelinfo mdl, int shader) {
    
    char scoreString[10];
    snprintf(scoreString, 9, "%d", (int)streak);
    int scoreLength = strlen(scoreString);
    int scoreDigits[8];
    for (int i = 0; i < 8; i++) {
        scoreDigits[i] = ((int)streak / (int)pow(10, i)) % 10;
        if (i > scoreLength - 1) scoreDigits[i] = 10;
    }
    glUseProgram(shader);

    mat4f_init(model);
    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, projection);
    glUniform1iv(glGetUniformLocation(shader, "scoreDigits"), 8, scoreDigits);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mdl.texture.tex);
    glBindVertexArray(mdl.vao);
    glDrawElementsInstanced(GL_TRIANGLES, mdl.size, GL_UNSIGNED_SHORT, 0, 4);
}