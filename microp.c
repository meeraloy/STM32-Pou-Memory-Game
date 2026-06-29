#include <stdint.h>

// --- BARE METAL REGISTER MAPS ---
#define RCC_BASE            0x40021000
#define RCC_APB2ENR         (*(volatile uint32_t *)(RCC_BASE + 0x18))

#define GPIOA_BASE          0x40010800
#define GPIOA_CRL           (*(volatile uint32_t *)(GPIOA_BASE + 0x00))
#define GPIOA_IDR           (*(volatile uint32_t *)(GPIOA_BASE + 0x08))
#define GPIOA_ODR           (*(volatile uint32_t *)(GPIOA_BASE + 0x0C))

#define GPIOB_BASE          0x40010C00
#define GPIOB_CRL           (*(volatile uint32_t *)(GPIOB_BASE + 0x00))
#define GPIOB_CRH           (*(volatile uint32_t *)(GPIOB_BASE + 0x04))
#define GPIOB_ODR           (*(volatile uint32_t *)(GPIOB_BASE + 0x0C))
#define GPIOB_BSRR          (*(volatile uint32_t *)(GPIOB_BASE + 0x10))

#define EXTI_BASE           0x40010400
#define EXTI_IMR            (*(volatile uint32_t *)(EXTI_BASE + 0x00))
#define EXTI_FTSR           (*(volatile uint32_t *)(EXTI_BASE + 0x0C))
#define EXTI_PR             (*(volatile uint32_t *)(EXTI_BASE + 0x14))

#define AFIO_BASE           0x40010000
#define AFIO_MAPR           (*(volatile uint32_t *)(AFIO_BASE + 0x04))
#define AFIO_EXTICR1        (*(volatile uint32_t *)(AFIO_BASE + 0x08))

#define NVIC_ISER0          (*(volatile uint32_t *)(0xE000E100))

// --- CONFIGURATIONS ---
#define MAX_LEVEL 256
#define DEBOUNCE_DELAY 40000

// Pure Distinct Tone Frequencies
#define NOTE_C5   523  // Button 0 (White)
#define NOTE_E5   659  // Button 1 (Green)
#define NOTE_G5   784  // Button 2 (Yellow)
#define NOTE_C6   1047 // Button 3 (Red)

#define NOTE_D5   587
#define NOTE_A5   880
#define NOTE_E6   1319

uint8_t sequence[MAX_LEVEL];
uint16_t current_level = 0;
uint16_t high_score = 0;
volatile uint8_t game_state = 0; // 0=Menu, 1=Pou Plays Melody, 2=Player Copies
volatile uint32_t random_seed = 98765;

// Font Asset Array (0-9, L, V, H, I, :, S, T, A, R, G, M, E, !, N, X)
const uint8_t Font5x7[][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x00, 0x36, 0x36, 0x00, 0x00}, // :
    {0x26, 0x49, 0x49, 0x49, 0x32}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x7E, 0x09, 0x09, 0x09, 0x7E}, // A
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x02, 0x04, 0x02, 0x7F}, // M
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x7F, 0x08, 0x04, 0x02, 0x7F}, // N
    {0x63, 0x14, 0x08, 0x14, 0x63}  // X
};

// --- BIT-BANG I2C FOR OLED ---
void I2C_Delay(void) { for (volatile int i = 0; i < 4; i++); }
void I2C_Start(void) {
    GPIOB_BSRR = (1 << 6) | (1 << 7); I2C_Delay();
    GPIOB_BSRR = (1 << 23); I2C_Delay();
    GPIOB_BSRR = (1 << 22); I2C_Delay();
}
void I2C_Stop(void) {
    GPIOB_BSRR = (1 << 23); GPIOB_BSRR = (1 << 6); I2C_Delay();
    GPIOB_BSRR = (1 << 7); I2C_Delay();
}
void I2C_WriteByte(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        if (byte & 0x80) GPIOB_BSRR = (1 << 7); else GPIOB_BSRR = (1 << 23);
        byte <<= 1; I2C_Delay();
        GPIOB_BSRR = (1 << 6); I2C_Delay();
        GPIOB_BSRR = (1 << 22);
    }
    GPIOB_BSRR = (1 << 7); I2C_Delay();
    GPIOB_BSRR = (1 << 6); I2C_Delay();
    GPIOB_BSRR = (1 << 22);
}
void OLED_WriteCmd(uint8_t cmd) { I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x00); I2C_WriteByte(cmd); I2C_Stop(); }
void OLED_Init(void) {
    OLED_WriteCmd(0xAE); OLED_WriteCmd(0x20); OLED_WriteCmd(0x10);
    OLED_WriteCmd(0xB0); OLED_WriteCmd(0xC8); OLED_WriteCmd(0x00);
    OLED_WriteCmd(0x10); OLED_WriteCmd(0x40); OLED_WriteCmd(0x81);
    OLED_WriteCmd(0xFF); OLED_WriteCmd(0xA1); OLED_WriteCmd(0xA6);
    OLED_WriteCmd(0xA8); OLED_WriteCmd(0x3F); OLED_WriteCmd(0x8D);
    OLED_WriteCmd(0x14); OLED_WriteCmd(0xAF);
}
void OLED_Clear(void) {
    for (uint8_t i = 0; i < 8; i++) {
        OLED_WriteCmd(0xB0 + i); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
        I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
        for (uint8_t j = 0; j < 128; j++) I2C_WriteByte(0x00);
        I2C_Stop();
    }
}

// --- HARDWARE DRIVERS ---
void DelayMs(uint32_t ms) { for (volatile uint32_t i = 0; i < ms * 1100; i++); }
void PlayTone(uint32_t freq, uint32_t duration_ms) {
    if (freq == 0) { DelayMs(duration_ms); return; }
    uint32_t us_loop = 400000 / freq;
    uint32_t total_cycles = (duration_ms * 1000) / us_loop;
    for (uint32_t i = 0; i < total_cycles; i++) {
        GPIOB_BSRR = (1 << 8); for (volatile uint32_t d = 0; d < us_loop / 12; d++);
        GPIOB_BSRR = (1 << 24); for (volatile uint32_t d = 0; d < us_loop / 12; d++);
    }
}

void Hardware_LedOn(uint8_t color_idx) {
    if(color_idx == 0) GPIOB_BSRR = (1 << 0);  // PB0 White
    if(color_idx == 1) GPIOB_BSRR = (1 << 1);  // PB1 Green
    if(color_idx == 2) GPIOB_BSRR = (1 << 10); // PB10 Yellow
    if(color_idx == 3) GPIOB_BSRR = (1 << 11); // PB11 Red
}
void Hardware_LedOff(void) { GPIOB_BSRR = (1 << 16) | (1 << 17) | (1 << 26) | (1 << 27); }
void Hardware_AllLedsOn(void) { GPIOB_BSRR = (1 << 0) | (1 << 1) | (1 << 10) | (1 << 11); }

// --- HUD RENDERING ---
void OLED_PutChar(uint8_t x, uint8_t page, char c) {
    uint8_t idx = 0;
    if (c >= '0' && c <= '9') idx = c - '0';
    else if (c == 'L') idx = 10; else if (c == 'V') idx = 11;
    else if (c == 'H') idx = 12; else if (c == 'I') idx = 13;
    else if (c == ':') idx = 14; else if (c == 'S') idx = 15;
    else if (c == 'T') idx = 16; else if (c == 'A') idx = 17;
    else if (c == 'R') idx = 18; else if (c == 'G') idx = 19;
    else if (c == 'M') idx = 20; else if (c == 'E') idx = 21;
    else if (c == '!') idx = 22; else if (c == 'N') idx = 23;
    else if (c == 'X') idx = 24; else return;

    OLED_WriteCmd(0xB0 + page);
    OLED_WriteCmd(x & 0x0F);
    OLED_WriteCmd(0x10 | ((x >> 4) & 0x0F));
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int i=0; i<5; i++) I2C_WriteByte(Font5x7[idx][i]);
    I2C_WriteByte(0x00); I2C_Stop();
}

void OLED_PrintHUD(uint16_t level, uint16_t high) {
    if (level >= 21) return;
    OLED_PutChar(2,  0, 'L'); OLED_PutChar(8,  0, 'V'); OLED_PutChar(14, 0, 'L'); OLED_PutChar(20, 0, ':');
    OLED_PutChar(26, 0, '0' + (level / 10)); OLED_PutChar(32, 0, '0' + (level % 10));

    OLED_PutChar(88, 0, 'H'); OLED_PutChar(94, 0, 'I'); OLED_PutChar(100,0, ':');
    OLED_PutChar(106,0, '0' + (high / 10)); OLED_PutChar(112,0, '0' + (high % 10));
}

// --- ANIMATED POU EXPRESSION GRAPHICS ---
void DrawFace_Sleeping(void) {
    if (current_level >= 21) { OLED_Clear(); return; }
    OLED_Clear(); OLED_PrintHUD(current_level, high_score);
    OLED_WriteCmd(0xB3); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) I2C_WriteByte((j >= 30 && j <= 45) || (j >= 80 && j <= 95) ? 0x01 : 0x00);
    I2C_Stop();
    OLED_WriteCmd(0xB5); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) I2C_WriteByte(j >= 58 && j <= 70 ? 0x80 : 0x00);
    I2C_Stop();
}

void DrawFace_Singing(void) {
    if (current_level >= 21) return;
    OLED_Clear(); OLED_PrintHUD(current_level, high_score);
    OLED_WriteCmd(0xB3); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) {
        if(j==30 || j==45 || j==80 || j==95) I2C_WriteByte(0x06);
        else if((j>30 && j<35) || (j>90 && j<95)) I2C_WriteByte(0x02);
        else if((j>=35 && j<=40) || (j>=85 && j<=90)) I2C_WriteByte(0x01);
        else I2C_WriteByte(0x00);
    }
    I2C_Stop();
    OLED_WriteCmd(0xB5); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) I2C_WriteByte(j>=56 && j<=72 ? 0x3E : 0x00);
    I2C_Stop();
}

void DrawFace_Focus(void) {
    if (current_level >= 21) return;
    OLED_Clear(); OLED_PrintHUD(current_level, high_score);
    OLED_WriteCmd(0xB3); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) I2C_WriteByte((j>=28 && j<=47) || (j>=78 && j<=97) ? 0x1C : 0x00);
    I2C_Stop();
    OLED_WriteCmd(0xB5); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) I2C_WriteByte(j>=58 && j<=70 ? 0x1C : 0x00);
    I2C_Stop();
}

void DrawFace_Sad(void) {
    OLED_Clear(); OLED_PrintHUD(0, high_score);
    OLED_WriteCmd(0xB3); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) I2C_WriteByte((j >= 32 && j <= 34) || (j >= 42 && j <= 44) || (j >= 82 && j <= 84) || (j >= 92 && j <= 94) ? 0x0F : 0x00);
    I2C_Stop();
    OLED_WriteCmd(0xB5); OLED_WriteCmd(0x00); OLED_WriteCmd(0x10);
    I2C_Start(); I2C_WriteByte(0x78); I2C_WriteByte(0x40);
    for(int j=0; j<128; j++) { if(j==54 || j==74) I2C_WriteByte(0xC0); else if(j>54 && j<74) I2C_WriteByte(0x80); else I2C_WriteByte(0x00); }
    I2C_Stop();
}

// --- MUSIC & AUDIO THEMES ---
void Play_MarioIntro(void) {
    Hardware_AllLedsOn();
    PlayTone(NOTE_E5, 110); DelayMs(40); PlayTone(NOTE_E5, 110); DelayMs(90); PlayTone(NOTE_E5, 110); DelayMs(90);
    PlayTone(NOTE_C5, 90);  DelayMs(40); PlayTone(NOTE_E5, 110); DelayMs(90); PlayTone(NOTE_G5, 120); DelayMs(240);
    PlayTone(NOTE_C5/2, 140); DelayMs(200); Hardware_LedOff();
}

void PlayGameTone(uint8_t color_idx, uint32_t variable_duration) {
    uint32_t target_note = NOTE_C5;
    if (color_idx == 0) target_note = NOTE_C5;
    if (color_idx == 1) target_note = NOTE_E5;
    if (color_idx == 2) target_note = NOTE_G5;
    if (color_idx == 3) target_note = NOTE_C6;
    Hardware_LedOn(color_idx);
    PlayTone(target_note, variable_duration);
    Hardware_LedOff();
}

// SAD MELODY SEQUENCE
void PlaySadSong(void) {
    DrawFace_Sad();
    PlayTone(NOTE_D5, 300); DelayMs(50);
    PlayTone(NOTE_C5, 300); DelayMs(50);
    PlayTone(NOTE_C5/2, 600);
}

// HAPPY PARTY ANIMATION
void PlayHappyParty(void) {
    for (int party = 0; party < 3; party++) {
        GPIOB_BSRR = (1 << 0) | (1 << 10);
        PlayTone(NOTE_G5, 60);
        Hardware_LedOff();

        GPIOB_BSRR = (1 << 1) | (1 << 11);
        PlayTone(NOTE_C6, 60);
        Hardware_LedOff();
    }
}

void HandleGameOver(void) {
    game_state = 0;
    if ((current_level - 1) > high_score) high_score = current_level - 1;
    PlaySadSong();
    current_level = 0;
    DelayMs(1500);
}

void GenerateNextSequence(void) {
    if (current_level >= MAX_LEVEL) return;
    random_seed = random_seed * 1103515245 + 12345;
    sequence[current_level] = (uint32_t)(random_seed / 65536) % 4;
    current_level++;
}

void ShowSequence(void) {
    uint32_t playback_speed = 350;
    if (current_level >= 6 && current_level <= 12)  playback_speed = 220;
    if (current_level >= 13) playback_speed = 130;

    for (int i = 0; i < current_level; i++) {
        DrawFace_Singing();
        if (current_level >= 13 && current_level <= 20) {
            PlayGameTone(sequence[i], playback_speed + (sequence[i] * 35));
        } else {
            PlayGameTone(sequence[i], playback_speed);
        }
        DrawFace_Sleeping();
        DelayMs(playback_speed / 2);
    }
}

int GetButtonPressed(void) {
    uint32_t idr = GPIOA_IDR;
    if (!(idr & (1 << 3))) return 0; // White
    if (!(idr & (1 << 2))) return 1; // Green
    if (!(idr & (1 << 1))) return 2; // Yellow
    if (!(idr & (1 << 0))) return 3; // Red
    return -1;
}

void EXTI0_IRQHandler(void) {
    if (EXTI_PR & (1 << 0)) {
        EXTI_PR |= (1 << 0);
        for(volatile int i=0; i<DEBOUNCE_DELAY; i++);
        if (game_state == 0) { current_level = 0; game_state = 1; }
    }
}

int main(void) {
    RCC_APB2ENR |= (1 << 2) | (1 << 3) | (1 << 0);
    AFIO_MAPR &= ~0x07000000; AFIO_MAPR |=  0x02000000;

    // Input Buttons PA0-PA3
    GPIOA_CRL &= ~0x0000FFFF; GPIOA_CRL |=  0x00008888; GPIOA_ODR |=  0x0000000F;

    // Outputs Pins (PB0, PB1, PB6, PB7, PB8, PB10, PB11)
    GPIOB_CRL &= ~0xFF0000FF; GPIOB_CRL |=  0x55000022;
    GPIOB_CRH &= ~0x0000FF0F; GPIOB_CRH |=  0x00002202;

    AFIO_EXTICR1 &= ~0x000F; EXTI_IMR |= (1 << 0); EXTI_FTSR |= (1 << 0); NVIC_ISER0 |= (1 << 6);

    OLED_Init();
    DrawFace_Sleeping();

    while (1) {
        if (game_state == 0) {
            random_seed += 11;
        }
        else if (game_state == 1) {
            if (current_level == 0) {
                OLED_Clear();
                OLED_PutChar(32, 3, 'S'); OLED_PutChar(38, 3, 'T'); OLED_PutChar(44, 3, 'A'); OLED_PutChar(50, 3, 'R'); OLED_PutChar(56, 3, 'T');
                OLED_PutChar(68, 3, 'G'); OLED_PutChar(74, 3, 'A'); OLED_PutChar(80, 3, 'M'); OLED_PutChar(86, 3, 'E'); OLED_PutChar(92, 3, '!');
                Play_MarioIntro();
                DelayMs(400);
            }
            GenerateNextSequence();
            ShowSequence();
            DelayMs(100);
            game_state = 2;
        }
        else if (game_state == 2) {
            DrawFace_Focus();
            for (int step = 0; step < current_level; step++) {
                int expected_btn = sequence[step];
                int pressed_btn = -1;

                // 1. Scan for the player's contact
                while (1) {
                    uint32_t idr = GPIOA_IDR;
                    if (!(idr & (1 << 3))) { pressed_btn = 0; break; }
                    if (!(idr & (1 << 2))) { pressed_btn = 1; break; }
                    if (!(idr & (1 << 1))) { pressed_btn = 2; break; }
                    if (!(idr & (1 << 0))) { pressed_btn = 3; break; }
                    if (game_state == 0) break;
                }

                if (game_state == 0) break;

                // 2. PLAY USER TONE IMMEDIATELY
                PlayGameTone(pressed_btn, 250);

                // 3. EVALUATE RIGHT AWAY
                if (pressed_btn != expected_btn) {
                    HandleGameOver();
                    break;
                }

                // 4. CLEAN TIME DEBOUNCE (Fixes the stuck release problem!)
                DelayMs(200);

                // 5. ADVANCE ROUND ONCE COMPLETED
                if (step == current_level - 1) {
                    PlayHappyParty();
                    DelayMs(600);
                    game_state = 1;
                }
            }
        }
    }
}
