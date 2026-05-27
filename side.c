#include "raylib.h"
#include <string.h>
#include <stdio.h>

// Struct blueprints matching your requirements
typedef struct {
    char alphabet;
    const char *morsecode;
} alphabets_morse;

typedef struct {
    float press_time;
    char input_buffer[16];
} pressed_time;

typedef struct {
    float posX;
    float posY;
    float speed;
} Note;

void set_rand_alphabets(alphabets_morse *alphabets, alphabets_morse *rand_alphabets)
{
    for (int i = 0; i < 26; i++)
    {
        int rand_num = GetRandomValue(0, 25);
        rand_alphabets[i] = alphabets[rand_num];
    }
}

void draw_rand_alphabets(alphabets_morse *rand_alphabets, int activeIndex, pressed_time currentPress) {
    // Center-display the single active alphabet symbol the player is trying to solve
    DrawText("TYPE THIS LETTER IN MORSE:", 150, 40, 20, LIGHTGRAY);
    DrawText(TextFormat("%c", rand_alphabets[activeIndex].alphabet), 370, 70, 80, GOLD);
    
    // Draw what the player has typed into their buffer so far
    DrawText("Your Input Buffer:", 150, 180, 20, LIGHTGRAY);
    DrawText(currentPress.input_buffer, 370, 210, 30, LIME);

    // Target Hit Zone Visual (The "Clicking Space")
    DrawRectangleLines(400 - 50, 450, 100, 40, WHITE);
    DrawText("HIT ZONE", 365, 460, 14, GRAY);
}

// --- FIX 2: Fixed Logic Gameplay Notes Drawer ---
void gameplay(alphabets_morse *rand_alphabets, int activeIndex, Note *notes) {
    int codeLength = strlen(rand_alphabets[activeIndex].morsecode);

    for(int i = 0; i < strlen(rand_alphabets[i].morsecode); i++){
        for (int j = 0; j < codeLength; j++) {
        // Space symbols out horizontally using 'j' so they follow each other like a track
            float symbolOffsetX = notes->posX + (j * 70);

            if (rand_alphabets[activeIndex].morsecode[j] == '-') {
                // Draw a Dash
                DrawRectangle(symbolOffsetX, notes->posY, 50, 20, SKYBLUE);
            }
            else if (rand_alphabets[activeIndex].morsecode[j] == '.') {
                // Draw a Dot (DrawCircle coordinates center on position, so shift slightly)
                DrawCircle(symbolOffsetX + 25, notes->posY + 10, 15, ORANGE);
            }
        }
    }
}

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 600;
    InitWindow(screenWidth, screenHeight, "Morse Code Rhythm Game");

    // Initialize 3 test letters for structural layout
    alphabets_morse alphabet_array[] = {
        {'A', ".-"}, {'B', "-..."}, {'C', "-.-."}, {'D', "-.."}, {'E', "."}, {'F', "..-."}, {'G', "--."}, {'H', "...."}, {'I', ".."}, {'J', ".---"}, {'K', "-.-"}, {'L', ".-.."}, {'M', "--"}, {'N', "-."}, {'O', "---"}, {'P', ".--."}, {'Q', "--.-"}, {'R', ".-."}, {'S', "..."}, {'T', "-"}, {'U', "..-"}, {'V', "...-"}, {'W', ".--"}, {'X', "-..-"}, {'Y', "-.--"}, {'Z', "--.."}};

    alphabets_morse rand_alphabets[26];

    pressed_time currentPress = { 0.0f, "" };
    
    // Position notes way off to the right side so they scroll into view
    Note scrollingNotes = { 850.0f, 450.0f, 250.0f }; 
    
    Sound dash_sound = LoadSound("audio/dash.mp3");
    Sound dot_sound = LoadSound("audio/dot.mp3");

    int activeLetterIdx = 0;
    int score = 0;

    SetTargetFPS(60);

    set_rand_alphabets(alphabet_array, rand_alphabets);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // 1. UPDATE: Move the rhythmic notes leftwards towards the target zone
        scrollingNotes.posX -= scrollingNotes.speed * dt;

        // 2. INPUT PROCESSING: Detect spaces (Using Pass-by-Pointer & Operator)
        if (IsKeyDown(KEY_SPACE)) {
            currentPress.press_time += dt;
            PlaySound(dash_sound);
        }
        else if (IsKeyReleased(KEY_SPACE)) {
            // Check short vs long holds
            if (currentPress.press_time < 0.25f) {
                strcat(currentPress.input_buffer, ".");
            } else {
                strcat(currentPress.input_buffer, "-");
            }
            currentPress.press_time = 0.0f; // Reset timer
        }

        // 3. EVALUATION: Did the player finish typing the sequence?
        int targetLen = strlen(alphabet_array[activeLetterIdx].morsecode);
        int currentLen = strlen(currentPress.input_buffer);

        if (currentLen >= targetLen) {
            // Is it a perfect match?
            if (strcmp(currentPress.input_buffer, alphabet_array[activeLetterIdx].morsecode) == 0) {
                // Check if the physical note block was inside the Hit Zone boundary [300, 500]
                if (scrollingNotes.posX >= 300 && scrollingNotes.posX <= 500) {
                    score += 100; // Rhythm Hit!
                } else {
                    score += 30;  // Correct Morse sequence, but off-beat
                }
            }
            
            // Clear buffer and advance to the next random letter regardless
            currentPress.input_buffer[0] = '\0'; 
            activeLetterIdx = (activeLetterIdx + 1) % 3;
            scrollingNotes.posX = 850.0f; // Reset note position back to the right side
        }

        // Reset note tracking automatically if it sails completely past the screen left edge
        if (scrollingNotes.posX < -300) {
            scrollingNotes.posX = 850.0f;
            currentPress.input_buffer[0] = '\0';
            activeLetterIdx = (activeLetterIdx + 1) % 3;
        }

        // 4. DRAW SYSTEM PIPELINE
        BeginDrawing();
            ClearBackground(BLACK);

            // Draw HUD elements
            DrawText(TextFormat("SCORE: %05d", score), 25, 25, 30, GREEN);

            // Draw current layout interfaces
            draw_rand_alphabets(rand_alphabets, activeLetterIdx, currentPress);
            
            // Render the moving rhythm objects
            gameplay(rand_alphabets, activeLetterIdx, &scrollingNotes);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}