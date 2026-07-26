#define SDL_MAIN_USE_CALLBACKS
#define STB_IMAGE_IMPLEMENTATION
#define STB_VORBIS_IMPLEMENTATION
#define GL_SILENCE_DEPRECATION

#include <stdio.h>
#include <stdlib.h>

#include <SDL3/SDL_main.h>

#include "program.h"

static SDL_Window *window = NULL;
SDL_GLContext context = NULL;
ALCdevice *aldevice = NULL;
ALCcontext *alcontext = NULL;
bool running;
Uint64 ticks;
double deltaTime = 0.0;
bool isGLES = false;
int ww = 1280;
int wh = 720;
const char *basePath;
const char *prefPath;
SDL_JoystickID *joyIDs;
SDL_Joystick *joy;
int songState;
int songProgressTicks = 0;
float songProgressTime = 0.0;

mouseState mouse;
keyboardstate keys;

cameraMove cam;

framebuffer sceneFB;
framebuffer uiFB;
framebuffer textFB;
unsigned int shaderProgram[8];
modelinfo models[8];

unsigned int textShader;
modelinfo textModel;
character characters[128];

mat4f model;
mat4f view;
mat4f projection, projPersp, projOrtho;
vec3f cameraPos = {0.0, 0.75, 0.0};
vec3f cameraFront = {0.0, 0.0, -1.0};
vec3f cameraUp = {0.0, 1.0, 0.0};
vec3f lightPos = {0.0, 1.0, -1.5};
int buttonStates[5] = {0};
float strikelinePos = 0.5625;
inputItem inputQueue[64];
float hitWindow = 0.1;
int streak = 0;
float score = 0.0;
int multiplier = 1;
bool hitStrumThisFrame = 0;

unsigned int alsource, albuffer;

void addToInputQueue(keystate *key) {
    inputItem newQueue[64];
    memcpy(&newQueue[1], inputQueue, 63*sizeof(inputItem));
    newQueue[0].key = key;
    alGetSourcef(alsource, AL_SEC_OFFSET, &newQueue[0].songTime);
    memcpy(inputQueue, newQueue, 64*sizeof(inputItem));
}

SDL_AppResult SDL_AppEvent (void *appstate, SDL_Event *event) {
    switch (event->type) {
        case SDL_EVENT_QUIT:
            running = 0;
            return SDL_APP_SUCCESS;
            break;
        case SDL_EVENT_KEY_DOWN:
            switch (event->key.key) {
                case SDLK_W:
                    cam.forwards = 1;
                    break;
                case SDLK_A:
                    cam.left = 1;
                    break;
                case SDLK_S:
                    cam.backwards = 1;
                    break;
                case SDLK_D:
                    cam.right = 1;
                    break;
                case SDLK_SPACE:
                    cam.up = 1;
                    break;
                case SDLK_LSHIFT:
                    cam.down = 1;
                    break;
                case SDLK_LEFT:
                    cam.yawl = 1;
                    break;
                case SDLK_RIGHT:
                    cam.yawr = 1;
                    break;
                case SDLK_R:
                    restartChart(activeSongChart, activeSongMeta, alsource);
                    break;
                case SDLK_RETURN:
                    alGetSourcei(alsource, AL_SOURCE_STATE, &songState);
                    if (songState == AL_PLAYING) alSourcePause(alsource);
                    else alSourcePlay(alsource);
                    isPlaying = !isPlaying;
                    break;
                case SDLK_1:
                    if (!keys.green.held) {
                        keys.green.down = 1;
                        addToInputQueue(&keys.green);
                    }
                    keys.green.held = 1;
                    buttonStates[0] = 1;
                    break;
                case SDLK_2:
                    if (!keys.red.held) {
                        keys.red.down = 1;
                        addToInputQueue(&keys.red);
                    }
                    keys.red.held = 1;
                    buttonStates[1] = 1;
                    break;
                case SDLK_3:
                    if (!keys.yellow.held) {
                        keys.yellow.down = 1;
                        addToInputQueue(&keys.yellow);
                    }
                    keys.yellow.held = 1;
                    buttonStates[2] = 1;
                    break;
                case SDLK_4:
                    if (!keys.blue.held) {
                        keys.blue.down = 1;
                        addToInputQueue(&keys.blue);
                    }
                    keys.blue.held = 1;
                    buttonStates[3] = 1;
                    break;
                case SDLK_5:
                    if (!keys.orange.held) {
                        keys.orange.down = 1;
                        addToInputQueue(&keys.orange);
                    }
                    keys.orange.held = 1;
                    buttonStates[4] = 1;
                    break;
                case SDLK_RSHIFT:
                    if (!keys.up.held) {
                        keys.up.down = 1;
                        addToInputQueue(&keys.up);
                    }
                    keys.up.held = 1;
                    break;
                case SDLK_RCTRL:
                    if (!keys.down.held) {
                        keys.down.down = 1;
                        addToInputQueue(&keys.down);
                    }
                    keys.down.held = 1;
                    break;
                default:
                    break;
            }
            break;
        case SDL_EVENT_KEY_UP:
            switch (event->key.key) {
                case SDLK_W:
                    cam.forwards = 0;
                    break;
                case SDLK_A:
                    cam.left = 0;
                    break;
                case SDLK_S:
                    cam.backwards = 0;
                    break;
                case SDLK_D:
                    cam.right = 0;
                    break;
                case SDLK_SPACE:
                    cam.up = 0;
                    break;
                case SDLK_LSHIFT:
                    cam.down = 0;
                    break;
                case SDLK_LEFT:
                    cam.yawl = 0;
                    break;
                case SDLK_RIGHT:
                    cam.yawr = 0;
                    break;
                case SDLK_1:
                    keys.green.up = 1;
                    keys.green.held = 0;
                    buttonStates[0] = 0;
                    addToInputQueue(&keys.green);
                    break;
                case SDLK_2:
                    keys.red.up = 1;
                    keys.red.held = 0;
                    buttonStates[1] = 0;
                    addToInputQueue(&keys.red);
                    break;
                case SDLK_3:
                    keys.yellow.up = 1;
                    keys.yellow.held = 0;
                    buttonStates[2] = 0;
                    addToInputQueue(&keys.yellow);
                    break;
                case SDLK_4:
                    keys.blue.up = 1;
                    keys.blue.held = 0;
                    buttonStates[3] = 0;
                    addToInputQueue(&keys.blue);
                    break;
                case SDLK_5:
                    keys.orange.up = 1;
                    keys.orange.held = 0;
                    buttonStates[4] = 0;
                    addToInputQueue(&keys.orange);
                    break;
                case SDLK_RSHIFT:
                    keys.up.up = 1;
                    keys.up.held = 0;
                    break;
                case SDLK_RCTRL:
                    keys.down.up = 1;
                    keys.down.held = 0;
                    break;
                default:
                    break;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            SDL_GetMouseState(&mouse.x, &mouse.y);
            mouse.down = 1;
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            mouse.down = 0;
            break;    
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
            switch (event->jbutton.button) {
                case 0:
                    if (!keys.green.held) {
                        keys.green.down = 1;
                        addToInputQueue(&keys.green);
                    }
                    keys.green.held = 1;
                    buttonStates[0] = 1;
                    break;
                case 1:
                    if (!keys.red.held) {
                        keys.red.down = 1;
                        addToInputQueue(&keys.red);
                    }
                    keys.red.held = 1;
                    buttonStates[1] = 1;
                    break;
                case 4:
                    if (!keys.yellow.held) {
                        keys.yellow.down = 1;
                        addToInputQueue(&keys.yellow);
                    }
                    keys.yellow.held = 1;
                    buttonStates[2] = 1;
                    break;
                case 3:
                    if (!keys.blue.held) {
                        keys.blue.down = 1;
                        addToInputQueue(&keys.blue);
                    }
                    keys.blue.held = 1;
                    buttonStates[3] = 1;
                    break;
                case 6:
                    if (!keys.orange.held) {
                        keys.orange.down = 1;
                        addToInputQueue(&keys.orange);
                    }
                    keys.orange.held = 1;
                    buttonStates[4] = 1;
                    break;
                case 10:
                    printf("select\n");
                    break;
                case 11:
                    alGetSourcei(alsource, AL_SOURCE_STATE, &songState);
                    if (songState == AL_PLAYING) alSourcePause(alsource);
                    else alSourcePlay(alsource);
                    isPlaying = !isPlaying;
                    break;
                default:
                    break;
            }
            break;
        case SDL_EVENT_JOYSTICK_BUTTON_UP:
            switch (event->jbutton.button) {
                case 0:
                    keys.green.up = 1;
                    keys.green.held = 0;
                    buttonStates[0] = 0;
                    addToInputQueue(&keys.green);
                    break;
                case 1:
                    keys.red.up = 1;
                    keys.red.held = 0;
                    buttonStates[1] = 0;
                    addToInputQueue(&keys.red);
                    break;
                case 4:
                    keys.yellow.up = 1;
                    keys.yellow.held = 0;
                    buttonStates[2] = 0;
                    addToInputQueue(&keys.yellow);
                    break;
                case 3:
                    keys.blue.up = 1;
                    keys.blue.held = 0;
                    buttonStates[3] = 0;
                    addToInputQueue(&keys.blue);
                    break;
                case 6:
                    keys.orange.up = 1;
                    keys.orange.held = 0;
                    buttonStates[4] = 0;
                    addToInputQueue(&keys.orange);
                    break;
                default:
                    break;
            }
            break;
        case SDL_EVENT_JOYSTICK_HAT_MOTION:
            switch (event->jhat.value) {
                case 1:
                    if (!keys.up.held) {
                        keys.up.down = 1;
                        addToInputQueue(&keys.up);
                    }
                    break;
                case 4:
                    if (!keys.down.held) {
                        keys.down.down = 1;
                        addToInputQueue(&keys.down);
                    }
                    break;
                default:
                    break;
            }
            break;
        case SDL_EVENT_JOYSTICK_ADDED:
            joyIDs = SDL_GetJoysticks(NULL);
            joy = SDL_OpenJoystick(joyIDs[0]);
            if (joy) printf("Opened %s\n", SDL_GetJoystickName(joy));
            break;
        default:
            break;
    }
    return SDL_APP_CONTINUE;
}

void initDrawing(void) {

    textShader = shaderLoad("assets/shaders/text.vs", "assets/shaders/text.fs");
    glUseProgram(textShader);
    glUniform1i(glGetUniformLocation(textShader, "text"), 0);
    loadFont("assets/fonts/AvenirNext-DemiBold.ttf", wh/24);
    glGenVertexArrays(1, &textModel.vao);
    glGenBuffers(1, &textModel.vbo);
    glBindVertexArray(textModel.vao);
    glBindBuffer(GL_ARRAY_BUFFER, textModel.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float)*6*4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4*sizeof(float), 0);
    glBindVertexArray(0);

    mat4f_init(projOrtho);
    mat4f_init(projPersp);
    mat4f_trans_orthographic(projOrtho, 0.0, ww, 0.0, wh, 0.1, 100.0);
    mat4f_trans_perspective(projPersp, M_PI / 2.5, (float)ww/wh, 0.1, 100.0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_CULL_FACE);

    createFramebuffer(&sceneFB, ww, wh, 0);
    glUniform1i(glGetUniformLocation(sceneFB.shader, "tex"), 0);

    createFramebuffer(&uiFB, ww, wh, 0);
    glUniform1i(glGetUniformLocation(uiFB.shader, "tex"), 0);

    createFramebuffer(&textFB, ww, wh, 0);
    glUniform1i(glGetUniformLocation(textFB.shader, "tex"), 0);


    modelLoadTextured(&models[0], "assets/models/hw_side.gltf", "assets/textures/hw_side.png");
    shaderProgram[0] = shaderLoad("assets/shaders/textured.vs", "assets/shaders/highway.fs");
    glUseProgram(shaderProgram[0]);
    glUniform1i(glGetUniformLocation(shaderProgram[0], "tex"), 0);

    modelLoadTextured(&models[1], "assets/models/hw_track.gltf", "assets/textures/hw_track.png");
    shaderProgram[1] = shaderLoad("assets/shaders/textured.vs", "assets/shaders/highway.fs");
    glUseProgram(shaderProgram[1]);
    glUniform1i(glGetUniformLocation(shaderProgram[1], "tex"), 0);

    modelLoadTextured(&models[2], "assets/models/note.gltf", "assets/textures/note.png");
    shaderProgram[2] = shaderLoad("assets/shaders/note.vs", "assets/shaders/note.fs");
    vec3f light = {1.0, 1.0, 1.0};
    glUseProgram(shaderProgram[2]);
    glUniform3fv(glGetUniformLocation(shaderProgram[2], "lightColor"), 1, light);
    glUniform1i(glGetUniformLocation(shaderProgram[2], "tex"), 0);

    modelLoadTextured(&models[3], "assets/models/open.gltf", "assets/textures/open.png");
    shaderProgram[3] = shaderLoad("assets/shaders/open.vs", "assets/shaders/open.fs");
    glUseProgram(shaderProgram[3]);
    glUniform3fv(glGetUniformLocation(shaderProgram[3], "lightColor"), 1, light);
    glUniform1i(glGetUniformLocation(shaderProgram[3], "tex"), 0);

    modelLoadTextured(&models[4], "assets/models/strike.gltf", "assets/textures/strike.png");
    shaderProgram[4] = shaderLoad("assets/shaders/strike.vs", "assets/shaders/strike.fs");
    glUseProgram(shaderProgram[4]);
    glUniform3fv(glGetUniformLocation(shaderProgram[4], "lightColor"), 1, light);
    glUniform1i(glGetUniformLocation(shaderProgram[4], "tex"), 0);

    modelLoadTextured(&models[5], "assets/models/7segment.gltf", "assets/textures/7segment.png");
    shaderProgram[5] = shaderLoad("assets/shaders/score.vs", "assets/shaders/score.fs");
    glUseProgram(shaderProgram[5]);
    glUniform1i(glGetUniformLocation(shaderProgram[5], "tex"), 0);

    modelLoadTextured(&models[6], "assets/models/7segment.gltf", "assets/textures/7segment.png");
    shaderProgram[6] = shaderLoad("assets/shaders/streak.vs", "assets/shaders/streak.fs");
    glUseProgram(shaderProgram[6]);
    glUniform1i(glGetUniformLocation(shaderProgram[6], "tex"), 0);

    modelLoadTextured(&models[7], "assets/models/multiplier.gltf", "assets/textures/multiplier.png");
    shaderProgram[7] = shaderLoad("assets/shaders/textured.vs", "assets/shaders/multiplier.fs");
    glUseProgram(shaderProgram[7]);
    glUniform1i(glGetUniformLocation(shaderProgram[7], "tex"), 0);

    char songsDir[128];
    snprintf(songsDir, 127, "%ssongs/", prefPath);
    SDL_CreateDirectory(songsDir);
    //SDL_EnumerateDirectory(songsDir, listSongs, NULL);

    activeSongChart = loadChart(&activeSongMeta, CHART_DIFF_MEDIUM, "assets/songs/testchart/notes.chart");
    char songinfo[256];
    snprintf(songinfo, 255, "%s by %s\n%s (%s, %s)\ncharted by %s\n%d events\n", activeSongMeta.name, activeSongMeta.artist, activeSongMeta.album, activeSongMeta.genre, activeSongMeta.year, activeSongMeta.charter, activeSongMeta.eventCount);
    advanceNoteQueue(activeSongChart, activeSongMeta);

    vec3f color = {1.0, 1.0, 1.0};

    glBindFramebuffer(GL_FRAMEBUFFER, textFB.fbo);
    glClearColor(0.1f, 0.1f, 0.1f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    orthoMode();
    drawTextParametric(textShader, songinfo, 0.0, 0.95, 0.4, color);

}

void initAudio(void) {
    alGenSources(1, &alsource);
    alSourcef(alsource, AL_PITCH, 1);
    alSourcef(alsource, AL_GAIN, 0.25);
    alSource3f(alsource, AL_POSITION, 0, 0, 0);
    alSource3f(alsource, AL_VELOCITY, 0, 0, 0);
    alSourcei(alsource, AL_LOOPING, AL_FALSE);
    alSourcef(alsource, AL_REFERENCE_DISTANCE, 1);
    alSourcef(alsource, AL_MAX_DISTANCE, 50);
    alSourcef(alsource, AL_ROLLOFF_FACTOR, 1);

    short *output;
    int channels, sampleRate, samples;
    char songFullPath[128];
    snprintf(songFullPath, 127, "%s%s", basePath, "assets/songs/testchart/song.ogg");
    samples = stb_vorbis_decode_filename(songFullPath, &channels, &sampleRate, &output);
    if (!samples) {
        printf("Failed to load\n");
        return;
    }
    ALenum format;
    if (channels == 1) {
        format = AL_FORMAT_MONO16;
    } else if (channels == 2) {
        format = AL_FORMAT_STEREO16;
    } else {
        free(output);
        return;
    }

    alGenBuffers(1, &albuffer);
    alBufferData(albuffer, format, output, samples * channels * sizeof(short), sampleRate);
    free(output);
    alSourcei(alsource, AL_BUFFER, albuffer);

    alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);

    alSourcePlay(alsource);
    
}

void renderScene(void) {
    cameraMovement();
    alListener3f(AL_POSITION, cameraPos[0], cameraPos[1], cameraPos[2]);
    alListener3f(AL_VELOCITY, 0, 0, 0);
    float orientation[6] = {cameraFront[0], cameraFront[1], cameraFront[2], cameraUp[0], cameraUp[1], cameraUp[2]};
    alListenerfv(AL_ORIENTATION, orientation);
    vec3f viewCenter;
    vec3f_add(viewCenter, cameraPos, cameraFront);
    mat4f_lookat(view, cameraPos, viewCenter, cameraUp);

    memcpy(projection, projPersp, sizeof(mat4f));

    glCullFace(GL_BACK);

    mat4f_init(model);
    mat4f_trans_translate(model, 0.0, 0.0, -1.0+highwayPos);
    //mat4f_trans_rotate(model, (float)ticks/250, 0.0, 1.0, 0.0);
    glUseProgram(shaderProgram[0]);
    glUniform3fv(glGetUniformLocation(shaderProgram[0], "viewPos"), 3, cameraPos);
    glUseProgram(shaderProgram[1]);
    glUniform3fv(glGetUniformLocation(shaderProgram[1], "viewPos"), 3, cameraPos);
    loadUniformsAndDrawIndexed(models[0], shaderProgram[0]);
    loadUniformsAndDrawIndexed(models[1], shaderProgram[1]);
    mat4f_trans_translate(model, 0.0, 0.0, -2.0);
    loadUniformsAndDrawIndexed(models[0], shaderProgram[0]);
    loadUniformsAndDrawIndexed(models[1], shaderProgram[1]);
    mat4f_trans_translate(model, 0.0, 0.0, -2.0);
    loadUniformsAndDrawIndexed(models[0], shaderProgram[0]);
    loadUniformsAndDrawIndexed(models[1], shaderProgram[1]);

    drawStrikeline(models[4], shaderProgram[4]);

    drawNotes(models[2], shaderProgram[2]);
    drawOpenNotes(models[3], shaderProgram[3]);
}

void renderUI(void) {
    orthoMode();

    glUseProgram(textFB.shader);
    glBindTexture(GL_TEXTURE_2D, textFB.tex);
    glBindVertexArray(textFB.vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    drawScore(models[5], shaderProgram[5]);
    drawStreak(models[6], shaderProgram[6]);
    mat4f_init(model);
    mat4f_trans_translate(model, 987.5, 150.0, 0.0);
    int multiplierOffset = multiplier - 1;
    if (multiplier > 4) {
        multiplierOffset = 3 + multiplier/2;
    }
    glUseProgram(shaderProgram[7]);
    glUniform1f(glGetUniformLocation(shaderProgram[7], "multiplierOffset"), (float)multiplierOffset);
    loadUniformsAndDrawIndexed(models[7], shaderProgram[7]);
}

void draw(void) {
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFB.fbo);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    renderScene();

    glDisable(GL_DEPTH_TEST);

    glBindFramebuffer(GL_FRAMEBUFFER, uiFB.fbo);
    glClearColor(0.1f, 0.1f, 0.1f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    renderUI();

    glDisable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    
    glUseProgram(sceneFB.shader);
    glBindTexture(GL_TEXTURE_2D, sceneFB.tex);
    /*
    float caAmountX = 0;
    float caAmountY = 0;
    glUniform1f(glGetUniformLocation(fb.shader, "caAmountX"), caAmountX);
    glUniform1f(glGetUniformLocation(fb.shader, "caAmountY"), caAmountY);
    float hue = (float)((ticks / 20) % 360 ) / 360;
    vec3f filterColor;
    HSLtoRGB(&filterColor[0], &filterColor[1], &filterColor[2], hue, 0.25, 1.0);
    glUniform3fv(glGetUniformLocation(fb.shader, "filterColor"), 1, filterColor);
    glUniform1f(glGetUniformLocation(fb.shader, "filterAmount"), 1.0);
    glUniform1f(glGetUniformLocation(fb.shader, "time"), (float)ticks/1000);
    */
    glBindVertexArray(sceneFB.vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glUseProgram(uiFB.shader);
    glBindTexture(GL_TEXTURE_2D, uiFB.tex);
    glBindVertexArray(uiFB.vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    SDL_GL_SwapWindow(window);
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
    running = 1;
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    window = SDL_CreateWindow("tilt hero", ww, wh, SDL_WINDOW_OPENGL);
    context = SDL_GL_CreateContext(window);
    aldevice = alcOpenDevice(NULL);
    alcontext = alcCreateContext(aldevice, NULL);
    alcMakeContextCurrent(alcontext);

    basePath = SDL_GetBasePath();
    prefPath = SDL_GetPrefPath("", "tilthero");

    #ifdef __EMSCRIPTEN__
    isGLES = true;
    #else 
    glewInit();
    #endif
    
    initDrawing();
    initAudio();
    SDL_srand(SDL_GetTicks());
    cam.yawangle = -M_PI_2;
    cam.pitchangle = -0.5;
    adjustCF(cameraFront);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    Uint64 currentTicks = SDL_GetTicksNS();
    deltaTime = (double)(currentTicks - ticks) / 1000000000;
    ticks = currentTicks;
    hitStrumThisFrame = 0;
    if (isPlaying) {
        if (songProgressTime > 0.0) highwayPos = fmod(highwayPos + hyperspeed*deltaTime, 2.0);
        alGetSourcef(alsource, AL_SEC_OFFSET, &songProgressTime);
        advanceNoteQueue(activeSongChart, activeSongMeta);
        //songProgressTicks += deltaTime * (float)activeSongMeta.resolution / 60.0 * (float)currentTempo / 1000.0;
        //printf("%f\n", noteOffsetQueue[0]);
    }
    if (!hitStrumThisFrame && (keys.down.down || keys.up.down)) {
        streak = 0;
        multiplier = 1;
        //printf("broke streak\n");
        //printf("%f\t%d\t%dx\n", score, streak, multiplier);
    }
    draw();
    while (SDL_GetTicksNS() - currentTicks < 16666667) {
        SDL_DelayNS(1);
    }
    keys.green.down = 0;
    keys.green.up = 0;
    keys.red.down = 0;
    keys.red.up = 0;
    keys.yellow.down = 0;
    keys.yellow.up = 0;
    keys.blue.down = 0;
    keys.blue.up = 0;
    keys.orange.down = 0;
    keys.orange.up = 0;
    keys.up.down = 0;
    keys.up.up = 0;
    keys.down.down = 0;
    keys.down.up = 0;
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    alcMakeContextCurrent(NULL);
    alcDestroyContext(alcontext);
    alcCloseDevice(aldevice);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}