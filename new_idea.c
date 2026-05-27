#include <raylib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>

/*
    Project Checklist:
    Game saves.
    Load Images works properly.
*/

const int screenWidth = 800;
const int screenHeight = 600;

//-- Setting up Structs--

typedef enum GameScreen
{
    MENU,
    GAMEPLAY,
    MORSECODES,
    NONE,
} GameScreen;

typedef enum LevelScreen
{
    LEVEL_NONE,
    LEVEL_1,
    LEVEL_2,
} LevelScreen;

typedef enum TurnState
{
    TURN_LEVEL_NONE,
    PLAYER_TURN,
    ENEMY_TURN,
} TurnState;

typedef struct Button
{
    Rectangle bounds;
    bool isHovered;
    bool isClicked;
    const char *text;
    GameScreen targetScreen;
} Button;

typedef struct pressed_time
{
    float press_time;
    char input_buffer[6];
    char word[256];
    bool word_submitted;
} pressed_time;

typedef struct alphabets_morse
{
    char alphabet;
    char morsecode[8];
} alphabets_morse;

typedef struct enemies
{
    char name[16];
    int hp;
    int max_hp;
    int def;
    int dmg;
    const char is_weak_to[16];
    bool is_hurt;
    bool healed;
    bool def_up;
    Texture2D enemy_tex;
} enemies;

typedef struct player
{
    int hp;
    int max_hp;
    int def;
    int max_def;
    char is_weak_to[16];
    Texture2D player_tex;
} player;

typedef struct levels
{
    char name[32];
    bool completed;
} levels;

typedef struct attacks
{
    char name[16];
    int damage;
    char type[16];
    Texture2D attack_tex;
    Sound sound;
} attacks;

typedef struct abilities
{
    char name[16];
    int effect_num;
    Texture2D ability_tex;
    Sound ability_sound;
} abilities;

GameScreen current_screen = MENU;
LevelScreen current_level = LEVEL_NONE;
TurnState current_turn = PLAYER_TURN;

int calc_damage(attacks *attack, enemies *enemy, player *current_player, pressed_time currentinputs)
{
    float time_elapsed;
    int crit_chance = GetRandomValue(0, 100);
    int crit_damage_multiplier = 2;
    if (current_turn == PLAYER_TURN)
    {
        for (int i = 0; i < 4; i++)
        {
            if (strcmp(currentinputs.word, attack[i].name) == 0)
            {
                if (strcmp(attack[i].name, "BOMB") == 0)
                {
                    enemy->hp -= attack[i].damage - enemy->def;
                    if (strcmp(attack[i].type, "EXPLOSION") == 0 && strcmp(enemy->is_weak_to, "EXPLOSION") == 0)
                    {
                        enemy->hp -= attack[i].damage * 2 - enemy->def;
                        return i;
                    }
                }
                if (strcmp(attack[i].name, "AXE") == 0)
                {
                    enemy->hp -= attack[i].damage - enemy->def;
                }
                if (strcmp(attack[i].name, "SWORD") == 0)
                {
                    enemy->hp -= attack[i].damage * 2 - enemy->def;
                }
                if (strcmp(attack[i].name, "GRASS") == 0)
                {
                    enemy->hp -= attack[i].damage - enemy->def;
                }
                if (strcmp(attack[i].name, "GRASS") == 0 && strcmp(enemy->is_weak_to, "GRASS") == 0)
                {
                    enemy->hp -= attack[i].damage*2 - enemy->def;
                }
                if (strcmp(attack[i].type, "SLASH") == 0)
                {
                    if (crit_chance < 50)
                    {
                        enemy->hp -= attack[i].damage * 2 - enemy->def;
                    }
                }
                return i;
            }
        }
        return -1;
    }

    else if (current_turn == ENEMY_TURN)
    {
        current_player->hp -= enemy->dmg - current_player->def;
        return -1;
    }
    return -1;
}

int calc_ability(player *current_player, pressed_time current_input, abilities *ability)
{
    if(current_turn == PLAYER_TURN){
        for(int i = 0; i< 3; i++){
            if(strcmp(current_input.word, ability[i].name) == 0){
                if(strcmp(ability[i].name, "HEAL") == 0){
                    current_player->hp += ability[i].effect_num;
                    if(current_player->hp > current_player->max_hp){
                        current_player->hp = current_player->max_hp;
                    }
                }
                if(strcmp(ability[i].name, "DEF") == 0){
                    current_player->def += ability[i].effect_num;
                }
                return i;
            }
        }
    }
    return -1; 
}

void draw_turns(float *timer){
    if(*timer >= 0){
        if(current_turn == PLAYER_TURN){
            DrawText("Your Turn!", screenWidth/2, screenHeight/2, 80, WHITE);
            *timer -= GetFrameTime();
        }
        else if(current_turn == ENEMY_TURN){
            DrawText("Enemy Turn!", screenWidth/2, screenHeight/2, 80, WHITE);
            *timer -= GetFrameTime();
        }
    }
}

int enemy_ai(enemies *enemy, player *current_player, attacks *attack, abilities *ability, int *timer){
    
    if(!enemy->healed){
        if(enemy->hp <= enemy->max_hp/2){
            if(enemy->hp < enemy->max_hp){
                enemy->hp += ability[0].effect_num;
                enemy->healed = true;
            }
        }
    }

    if(!enemy->def_up){
        enemy->def += ability[1].effect_num;
        enemy->def_up = true;
    }
}

void save_game(levels *levels)
{
    FILE *game_save = fopen("game_save.txt", "w");
    if (game_save == NULL)
        return;

    fprintf(game_save, "Level_1_Completed: %d\n", levels[0].completed);
    fprintf(game_save, "Level_2_Completed: %d\n", levels[1].completed);
    fclose(game_save);
}

void load_game(levels *levels)
{
    FILE *game_save = fopen("game_save.txt", "r");
    if (game_save == NULL)
        return;

    int temp;
    fscanf(game_save, "Level_1_Completed: %d\n", &temp);
    levels[0].completed = (bool)temp;
    fscanf(game_save, "Level_2_Completed: %d\n", &temp);
    levels[1].completed = (bool)temp;

    fclose(game_save);
}

void draw_level(enemies enemy, Texture2D background)
{   
    DrawTexture(background, 0, 0, WHITE);
    // Original Texture Size is 200W, 150H
    DrawRectangle(screenWidth/2 - 20, screenHeight/2 - 20, enemy.hp / 3, 20, GREEN);
    DrawText(TextFormat("%d", enemy.hp), screenWidth/2 - 20, screenHeight/2 - 20, 20, WHITE);
}

void draw_player(player current_player)
{
    // DrawTextureEx(current_player.player_tex, (Vector2){100, 100}, 0.0f, 0.5f, WHITE);
    DrawText("current_player: ", 25, 25, 20, WHITE);
    DrawRectangle(25, 75, current_player.hp, 20, GREEN);
    DrawText(TextFormat("%d", current_player.hp), current_player.hp / 2, 75, 20, WHITE);
}

// --TEST--
void update_animation(int *current_frame, float *frame_timer, float frame_speed, int total_frames){
    *frame_timer += GetFrameTime();
    if (*frame_timer >= frame_speed)
    {
        (*current_frame)++;
        if (*current_frame >= total_frames)
            *current_frame = 0;
        *frame_timer = 0.0f;
    }
}

// animation (done probably)
void draw_enemy_animation(enemies *enemy, int current_frame)
{
    int scale = 4;
    int posX = screenWidth / 2 - (64*scale) / 2;
    int posY = screenHeight / 2 - (64 *scale) / 2;
    // * 64 because each frame is 64x64, totaling to 128x64.
    Rectangle source = {current_frame * 64, 0, 64, 64};
    Rectangle dest = {posX, posY, 64 * scale, 64* scale};
    DrawTexturePro(enemy->enemy_tex, source, dest, (Vector2){0, 0}, 0.0f, WHITE);
}

void draw_player_inputs_animation(Texture2D texture, float *timer, int current_frame)
{
    
    if(*timer >= 0){
        int scale = 4;
        int posX = screenWidth / 2 - (64*scale) / 2;
        int posY = screenHeight / 2 - (64 *scale) / 2;
        // * 64 because each frame is 64x64, totaling to 128x64.
        Rectangle source = {current_frame * 64, 0, 64, 64};
        Rectangle dest = {posX, posY, 64 * scale, 64* scale};
        DrawTexturePro(texture, source, dest, (Vector2){0, 0}, 0.0f, WHITE);
        *timer -= GetFrameTime();
    }
}

// --TEST--

void draw_pause_menu()
{
    DrawRectangle(0,0,screenWidth, screenHeight, Fade(BLACK, 0.5f));
    DrawText("Paused", 0, 0, 50, WHITE);
}

void draw_ending_screen(){
    DrawRectangle(0,0,screenWidth,screenHeight,YELLOW);
}

// -- MORSE CODE RELATED --
// Draw Morse Code (*FINISH)
void draw_view_morse_code(alphabets_morse *alphabet)
{
    int letters_per_row = 7;
    int spacingX = 100;
    int spacingY = 110;

    int startX = 80;
    int startY = 120;

    DrawText("Morse", screenWidth / 2 - MeasureText("Training Mode", 40) / 2, 25, 40, WHITE);

    for (int i = 0; i < 26; i++)
    {

        int col = i % letters_per_row;
        int row = i / letters_per_row;

        int posX = startX + (col * spacingX);
        int posY = startY + (row * spacingY);

        DrawText(TextFormat("%c", alphabet[i].alphabet), posX, posY, 80, WHITE);
        DrawText(TextFormat("%s", alphabet[i].morsecode), posX, posY + 70, 40, WHITE);
    }
}

// Draw Morse Code (*FINISH)
void write_morse(pressed_time *current_input, alphabets_morse *alphabet, attacks *attack, Sound dash_sound,abilities *ability)
{
    static float inactivityTimer = 0.0f;
    int current_len = strlen(current_input->word);
    float dt = GetFrameTime();
    if (IsKeyDown(KEY_SPACE))
    {
        current_input->press_time += GetFrameTime();
        PlaySound(dash_sound);
        inactivityTimer = 0.0f;
    }
    else if (IsKeyReleased(KEY_SPACE))
    {
        if (current_input->press_time < 0.2f)
            strcat(current_input->input_buffer, ".");
        else
            strcat(current_input->input_buffer, "-");

        current_input->press_time = 0.0f;
        inactivityTimer = 0.0f;
    }

    // Always count inactivity when key is not held
    if (!IsKeyDown(KEY_SPACE))
    {
        if (current_input->input_buffer[0] != '\0')
        {
            inactivityTimer += dt;

            if (inactivityTimer >= 0.5f)
            {
                for (int i = 0; i < 26; i++)
                {
                    if (strcmp(current_input->input_buffer, alphabet[i].morsecode) == 0)
                    {
                        if (current_len < 7)
                        {
                            current_input->word[current_len] = alphabet[i].alphabet;
                            current_input->word[current_len + 1] = '\0';
                        }
                        break;
                    }
                }

                memset(current_input->input_buffer, 0, sizeof(current_input->input_buffer));
                inactivityTimer = 0.0f;
            }
        }
        else if (current_input->word[0] != '\0')
        {
            // Buffer empty but word exists — count word boundary silence
            inactivityTimer += dt;

            if (inactivityTimer >= 1.5f)
            {
                // Word complete — handle submission here
                inactivityTimer = 0.0f;
            }
        }
        else
        {
            inactivityTimer = 0.0f;
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE))
    {
        if (current_len > 0)
        {
            current_input->word[current_len - 1] = '\0';
        }
    }

    if (strlen(current_input->word) == 7)
    {
        memset(current_input->word, 0, sizeof(current_input->word));
    }

    if (strlen(current_input->input_buffer) > 5)
    {
        memset(current_input->input_buffer, 0, sizeof(current_input->input_buffer));
    }

    for (int i = 0; i < 4; i++)
    {
        if (strcmp(current_input->word, attack[i].name) == 0)
        {
            current_input->word_submitted = true;
        }
        if(i <= 2){
            if(strcmp(current_input->word, ability[i].name) == 0)
            {
                current_input->word_submitted = true;
            }
        }
    }
}

// Draw Morse Code (*FINISH)
void draw_inputs(pressed_time current_input)
{
    DrawText(current_input.word, 25, 525, 50, WHITE);
    DrawText(current_input.input_buffer, 25, 575, 30, WHITE);
}

int main(void)
{
    InitAudioDevice();
    InitWindow(screenWidth, screenHeight, "Morse Code Game");

    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    int button_width = 200;
    int button_height = 50;
    int center_posY = screenHeight / 2 - button_height / 2;
    int center_posX = screenWidth / 2 - button_width / 2;
    int button_spacingY = 75;

    int current_attack = -1;
    int current_ability = -1;
    int enemy_attack;

    int enemy_frame = 0;
    float enemy_frame_timer = 0.0f;

    int attack_frame = 0;
    float attack_frame_timer = 0.0f;
    float frame_speed = 0.25f;

    // Timer for attack
    float appear_timer = 2.0f;
    bool is_paused = false;
 
    Sound dot_sound = LoadSound("audio/dot.mp3");
    Sound dash_sound = LoadSound("audio/dash.mp3");

    Music main_menu_music = LoadMusicStream("music/menu.mp3");
    main_menu_music.looping = true;

    Music level_selection_music = LoadMusicStream("music/gameplay.mp3");
    level_selection_music.looping = true;

    PlayMusicStream(main_menu_music);

    SetMusicVolume(level_selection_music, 1.0f);
    SetMusicVolume(main_menu_music, 1.0f);

    Image main_menu_background = LoadImage("image/background.png");
    Texture2D main_menu_background_tex = LoadTextureFromImage(main_menu_background);

    Image level1_background = LoadImage("image/level1.png");
    Texture2D level1_background_tex = LoadTextureFromImage(level1_background);

    // Setup alphabets and their respective morse code
    alphabets_morse alphabet_array[] = {
        {'A', ".-"}, {'B', "-..."}, {'C', "-.-."}, {'D', "-.."}, {'E', "."}, {'F', "..-."}, {'G', "--."}, {'H', "...."}, {'I', ".."}, {'J', ".---"}, {'K', "-.-"}, {'L', ".-.."}, {'M', "--"}, {'N', "-."}, {'O', "---"}, {'P', ".--."}, {'Q', "--.-"}, {'R', ".-."}, {'S', "..."}, {'T', "-"}, {'U', "..-"}, {'V', "...-"}, {'W', ".--"}, {'X', "-..-"}, {'Y', "-.--"}, {'Z', "--.."}};

    pressed_time current_inputs = {0};

    Button play_button = {{center_posX, center_posY, button_width, button_height}, false, false, "PLAY", GAMEPLAY};
    Button morse_code_button = {{center_posX, center_posY + button_spacingY, button_width, button_height}, false, false, "MORSE", MORSECODES};

    Button level_1_button = {{center_posX, center_posY, button_width, button_height}, false, false, "level_1_button", LEVEL_1};
    Button level_2_button = {{center_posX, center_posY + button_spacingY, button_width, button_height}, false, false, "level_2_button", LEVEL_2};

    levels level[2] = {{"Level_1", false}, {"Level_2", false}};
    LevelScreen previous_level = current_level;

    enemies enemy[] = {{"Dog", 1000, 1000, 35, 50, "GRASS", false, false, false}, // name, hp, max_hp, def 35, dmg, weakness, is_hurt, headled, def_up,
                       {"Monster", 1500, 1500, 50, 75, "BOMB", false, false, false}};

    player player_data = {500, 500, 15, "SLASH"};
    player current_player = player_data;

    enemy[0].enemy_tex = LoadTexture("image/spriteshettdoggy.png");
    enemy[1].enemy_tex = LoadTexture("image/baby.jpeg");

    attacks attack[] = {{"BOMB", 150, "EXPLOSION"},
                        {"AXE", 100, "SLASH"},
                        {"SWORD", 25, "SLASH"},
                        {"GRASS", 200, "GRASS"}};

    abilities ability[] = {{"HEAL", 50},
                           {"DEF", 25},
                           {"BUFF", 25}};

    attack[0].attack_tex = LoadTexture("image/explosion_sprite_sheet.png");
    attack[1].attack_tex = LoadTexture("image/axe-spritesheet.png");
    attack[2].attack_tex = LoadTexture("image/sword-spritesheet.png");
    attack[3].attack_tex = LoadTexture("image/grass-spritesheets.png");

    attack[0].sound = LoadSound("audio/roblox-explosion-sound.mp3");
    attack[1].sound = LoadSound("audio/axe.mp3");
    attack[2].sound = LoadSound("audio/sword.mp3");
    attack[3].sound = LoadSound("audio/grass.mp3");

    ability[0].ability_tex = LoadTexture("image/healing.png");
    ability[1].ability_tex= LoadTexture("image/shield.png");

    ability[0].ability_sound = LoadSound("audio/heal.mp3");
    ability[1].ability_sound = LoadSound("audio/def.mp3");

    load_game(level);
    while (!WindowShouldClose())
    {
        UpdateMusicStream(main_menu_music);
        UpdateMusicStream(level_selection_music);

        // This helps keep the word within their own respective page.
        if (current_level != previous_level)
        {
            current_player = player_data;
            memset(current_inputs.word, 0, sizeof(current_inputs.word));
            memset(current_inputs.input_buffer, 0, sizeof(current_inputs.input_buffer));
            previous_level = current_level;
        }

        switch (current_screen)
        {
        case NONE:
            break;
        case MENU:
            write_morse(&current_inputs, alphabet_array, attack, dash_sound, ability);

            if (CheckCollisionPointRec(GetMousePosition(), play_button.bounds) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                current_screen = play_button.targetScreen;

            else if (strcmp(current_inputs.word, "PLAY") == 0)
            {
                // Clear words, once it is submitted, so it won't get stuck in Gameplay
                memset(current_inputs.word, 0, sizeof(current_inputs.word));
                current_screen = play_button.targetScreen;
                current_inputs.word_submitted = false;
            }

            if (CheckCollisionPointRec(GetMousePosition(), morse_code_button.bounds) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                current_screen = morse_code_button.targetScreen;

            if (IsKeyPressed(KEY_ESCAPE))
            {
                current_screen = MENU;
            }

            if (current_screen != MENU)
            {
                StopMusicStream(main_menu_music);
            }
            if (current_screen == MENU && !IsMusicStreamPlaying(main_menu_music))
            {
                PlayMusicStream(main_menu_music);
            }
            break;
        case GAMEPLAY:
            // So this only works on level selecction and not inside the levels
            if (current_level == LEVEL_NONE)
            {
                if (CheckCollisionPointRec(GetMousePosition(), level_1_button.bounds) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    current_level = level_1_button.targetScreen;
                if (CheckCollisionPointRec(GetMousePosition(), level_2_button.bounds) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) /*&& level[0].completed == 1*/)
                    current_level = level_2_button.targetScreen;
                if (IsKeyPressed(KEY_ESCAPE))
                {
                    current_screen = MENU;
                    current_level = LEVEL_NONE;
                }
            }

            if (current_level != LEVEL_NONE || current_screen != GAMEPLAY)
            {
                StopMusicStream(level_selection_music);
            }

            if (current_level == LEVEL_NONE && !IsMusicStreamPlaying(level_selection_music) && current_screen == GAMEPLAY)
            {
                PlayMusicStream(level_selection_music);
            }

            switch (current_level)
            {
            case LEVEL_NONE:
                break;
            case LEVEL_1:
                update_animation(&enemy_frame, &enemy_frame_timer, frame_speed, 2); 
                update_animation(&attack_frame, &attack_frame_timer, frame_speed, 8);

                if (IsKeyPressed(KEY_ESCAPE))
                {
                    is_paused = !is_paused;
                }
                if(!is_paused){
                    switch (current_turn)
                    {
                    case PLAYER_TURN:
                        write_morse(&current_inputs, alphabet_array, attack, dash_sound,ability);
                        if (current_inputs.word_submitted)
                        {
                            // Timer
                            appear_timer = 2.0f;
                            current_attack = calc_damage(attack, enemy, &current_player, current_inputs);
                            current_ability = calc_ability(&current_player, current_inputs, ability);
                            if (current_attack != -1) PlaySound(attack[current_attack].sound);
                            if (current_ability != -1) PlaySound(ability[current_ability].ability_sound);

                            memset(current_inputs.word, 0, sizeof(current_inputs.word));
                            current_inputs.word_submitted = false;
                            current_turn = ENEMY_TURN;
                        }
                        break;
                    case ENEMY_TURN:
                        enemy_attack = calc_damage(attack, enemy, &current_player, current_inputs);
                        current_turn = PLAYER_TURN;
                    }
                    break;
                }
                if(enemy[0].hp <= enemy[0].hp / 2){
                    enemy[0].is_hurt = true;
                }

                if(enemy[0].hp <= 0){
                    level[0].completed = 1;
                    save_game(level);
                }
                break;
            case LEVEL_2:
                if (IsKeyPressed(KEY_ESCAPE))
                {
                    is_paused = !is_paused;
                }

                switch (current_turn)
                {
                case PLAYER_TURN:
                    write_morse(&current_inputs, alphabet_array, attack, dash_sound, ability);
                    if (current_inputs.word_submitted)
                    {
                        current_attack = calc_damage(attack, enemy, &current_player, current_inputs);
                        if (current_attack != -1)
                            PlaySound(attack[current_attack].sound);
                        memset(current_inputs.word, 0, sizeof(current_inputs.word));
                        current_inputs.word_submitted = false;
                        current_turn = ENEMY_TURN;
                    }
                    break;
                case ENEMY_TURN:
                    enemy_attack = calc_damage(attack, enemy, &current_player, current_inputs);
                    current_turn = PLAYER_TURN;
                }
                break;

            }

        case MORSECODES:
            if (IsKeyPressed(KEY_ESCAPE))
            {
                current_screen = MENU;
                current_level = LEVEL_NONE;
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);
        switch (current_screen)
        {
        case MENU:
            DrawTexture(main_menu_background_tex, 0, 0, WHITE);
            // Draw Main Menu
            DrawText("Main Menu", 320, 100, 40, WHITE);
            DrawText(".--. .-.. .- -.--", 320, 150, 20, WHITE);
            draw_inputs(current_inputs);
            // PlayButton
            DrawRectangleRec(play_button.bounds, BLACK);
            DrawText("Play", center_posX, center_posY, 50, WHITE);

            // View Morse Button
            DrawRectangleRec(morse_code_button.bounds, BLACK);
            DrawText("Morse", center_posX, center_posY + button_spacingY, 50, WHITE);
            break;

        case GAMEPLAY:
            if (current_level == LEVEL_NONE)
            {
                // Draw Gameplay Menu
                DrawRectangle(0, 0, screenWidth, screenHeight, YELLOW);
                DrawText("Game", 320, 100, 40, WHITE);

                // Level_1 Button
                DrawRectangleRec(level_1_button.bounds, BLACK);
                DrawText("Level 1", center_posX, center_posY, 50, WHITE);

                // Level_2 Button (Level 1 Completed)

                if (level[1].completed == 0)
                {
                    DrawRectangleRec(level_2_button.bounds, BLACK);
                    DrawText("LOCKED", center_posX, center_posY + button_spacingY, 50, WHITE);
                }
                else if (level[1].completed == 0)
                {
                    DrawRectangleRec(level_2_button.bounds, BLACK);
                    DrawText("Level 2", center_posX, center_posY + button_spacingY, 50, WHITE);
                }
            }

            switch (current_level)
            {
            case LEVEL_1:
                draw_level(enemy[0], level1_background_tex); // Honest bandit
                if(enemy[0].is_hurt == false){
                    draw_enemy_animation(&enemy[0], enemy_frame);
                }
                draw_player(current_player);
                draw_inputs(current_inputs);

                if(is_paused){
                    draw_pause_menu();
                }
                
                if(enemy[0].hp <= 0){
                    draw_ending_screen();
                }

                switch(current_level){
                    case PLAYER_TURN:
                        if (current_attack >= 0 && current_attack <= 3)
                        {
                            draw_player_inputs_animation(attack[current_attack].attack_tex, &appear_timer, attack_frame);
                        }
                        if (current_ability >= 0 && current_ability <= 2)
                        {
                            draw_player_inputs_animation(ability[current_ability].ability_tex, &appear_timer, attack_frame);
                        }
                    break;

                    case ENEMY_TURN:
                        break;     
                }
                break;

            case LEVEL_2:
                draw_level(enemy[1], level1_background_tex); // Devious Knight
                draw_player(current_player);
                draw_inputs(current_inputs);

                if (current_attack >= 0 && current_attack <= 3)
                {
                    draw_player_inputs_animation(attack[current_attack].attack_tex, &appear_timer, attack_frame);
                }
                break;
            }
            break;
        case MORSECODES:
            DrawRectangle(0, 0, screenWidth, screenWidth, PURPLE);
            draw_view_morse_code(alphabet_array);
        }
        EndDrawing();
        save_game(level);
    }
    UnloadMusicStream(main_menu_music);
    UnloadSound(dot_sound);
    UnloadSound(dash_sound);
    UnloadTexture(main_menu_background_tex);
    UnloadTexture(level1_background_tex);

    for (int i = 0; i < 4; i++)
    {
        UnloadTexture(attack[i].attack_tex);
        UnloadSound(attack[i].sound);

        if (i < 2)
        {
            UnloadTexture(enemy[i].enemy_tex);
            UnloadTexture(ability[i].ability_tex);
            UnloadSound(ability[i].ability_sound);
        }
    }
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
