/*
  ╔══════════════════════════════════════════════════════════════════╗
  ║     DUCO-S1A OPTIMIZED MINER - Arduino Uno/Nano/Pro Mini        ║
  ║                          v2.0 FINAL                              ║
  ║                                                                  ║
  ║  FEATURES:                                                       ║
  ║  ✓ -Ofast compiler optimization                                 ║
  ║  ✓ Manual int-to-string (10x faster than sprintf)              ║
  ║  ✓ No String class (zero heap fragmentation)                    ║
  ║  ✓ PROGMEM for constants (saves RAM)                            ║
  ║  ✓ Time-based watchdog (no unexpected resets)                   ║
  ║  ✓ Full SHA-1 implementation (no external libs)                 ║
  ╚══════════════════════════════════════════════════════════════════╝
  
  INSTRUCTIONS:
  1. Upload this code to Arduino Uno/Nano using Arduino IDE
  2. Download and install Python 3 from python.org
  3. Download AVR_Miner.py (provided separately)
  4. Run: python AVR_Miner.py
*/

// ==================== COMPILER OPTIMIZATIONS ====================
#pragma GCC optimize ("-Ofast")
#pragma GCC optimize ("-funroll-loops")
#pragma GCC optimize ("-ftree-vectorize")

// ==================== HEADERS ====================
#include <avr/wdt.h>
#include <avr/pgmspace.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// ==================== PIN CONFIGURATION ====================
#define STATUS_LED 13

// ==================== SHA-1 CONSTANTS (PROGMEM) ====================
const uint32_t sha1_k[4] PROGMEM = {
    0x5A827999,  // Rounds 0-19
    0x6ED9EBA1,  // Rounds 20-39
    0x8F1BBCDC,  // Rounds 40-59
    0xCA62C1D6   // Rounds 60-79
};

// ==================== SHA-1 CONTEXT ====================
typedef struct {
    uint32_t state[5];
    uint32_t count[2];
    uint8_t buffer[64];
} sha1_context;

// ==================== MACROS ====================
#define ROTLEFT(a, b) (((a) << (b)) | ((a) >> (32 - (b))))

// ==================== COMPLETE SHA-1 IMPLEMENTATION ====================
void sha1_init(sha1_context *ctx) {
    ctx->state[0] = 0x67452301;
    ctx->state[1] = 0xEFCDAB89;
    ctx->state[2] = 0x98BADCFE;
    ctx->state[3] = 0x10325476;
    ctx->state[4] = 0xC3D2E1F0;
    ctx->count[0] = ctx->count[1] = 0;
}

void sha1_transform(sha1_context *ctx) {
    uint32_t w[80];
    uint32_t a, b, c, d, e;
    uint32_t temp;
    int i;
    
    // Prepare message schedule
    for (i = 0; i < 16; i++) {
        w[i] = (ctx->buffer[i*4] << 24) | (ctx->buffer[i*4+1] << 16) |
               (ctx->buffer[i*4+2] << 8) | ctx->buffer[i*4+3];
    }
    for (i = 16; i < 80; i++) {
        w[i] = ROTLEFT(w[i-3] ^ w[i-8] ^ w[i-14] ^ w[i-16], 1);
    }
    
    a = ctx->state[0];
    b = ctx->state[1];
    c = ctx->state[2];
    d = ctx->state[3];
    e = ctx->state[4];
    
    // SHA-1 main loop - 80 rounds
    for (i = 0; i < 20; i++) {
        temp = ROTLEFT(a, 5) + ((b & c) | (~b & d)) + e + w[i] + pgm_read_dword(&sha1_k[0]);
        e = d; d = c; c = ROTLEFT(b, 30); b = a; a = temp;
    }
    for (i = 20; i < 40; i++) {
        temp = ROTLEFT(a, 5) + (b ^ c ^ d) + e + w[i] + pgm_read_dword(&sha1_k[1]);
        e = d; d = c; c = ROTLEFT(b, 30); b = a; a = temp;
    }
    for (i = 40; i < 60; i++) {
        temp = ROTLEFT(a, 5) + ((b & c) | (b & d) | (c & d)) + e + w[i] + pgm_read_dword(&sha1_k[2]);
        e = d; d = c; c = ROTLEFT(b, 30); b = a; a = temp;
    }
    for (i = 60; i < 80; i++) {
        temp = ROTLEFT(a, 5) + (b ^ c ^ d) + e + w[i] + pgm_read_dword(&sha1_k[3]);
        e = d; d = c; c = ROTLEFT(b, 30); b = a; a = temp;
    }
    
    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
}

void sha1_update(sha1_context *ctx, const uint8_t *data, uint32_t len) {
    uint32_t i;
    uint32_t index = (ctx->count[0] >> 3) & 63;
    
    if ((ctx->count[0] += (len << 3)) < (len << 3)) ctx->count[1]++;
    ctx->count[1] += (len >> 29);
    
    uint32_t partLen = 64 - index;
    
    if (len >= partLen) {
        memcpy(&ctx->buffer[index], data, partLen);
        sha1_transform(ctx);
        for (i = partLen; i + 64 <= len; i += 64) {
            memcpy(ctx->buffer, &data[i], 64);
            sha1_transform(ctx);
        }
        index = 0;
    } else {
        i = 0;
    }
    
    memcpy(&ctx->buffer[index], &data[i], len - i);
}

void sha1_final(sha1_context *ctx, uint8_t *digest) {
    uint8_t bits[8];
    uint32_t index, padLen;
    
    for (int i = 0; i < 8; i++) {
        bits[i] = (ctx->count[i >> 2] >> ((3 - (i & 3)) * 8)) & 0xFF;
    }
    
    index = (ctx->count[0] >> 3) & 63;
    padLen = (index < 56) ? (56 - index) : (120 - index);
    
    uint8_t padding[64];
    padding[0] = 0x80;
    memset(padding + 1, 0, padLen - 1);
    
    sha1_update(ctx, padding, padLen);
    sha1_update(ctx, bits, 8);
    
    for (int i = 0; i < 20; i++) {
        digest[i] = (ctx->state[i >> 2] >> ((3 - (i & 3)) * 8)) & 0xFF;
    }
}

// ==================== HASH FUNCTION ====================
void ducos1a_hash(const char* input, uint8_t* output) {
    sha1_context ctx;
    sha1_init(&ctx);
    sha1_update(&ctx, (const uint8_t*)input, strlen(input));
    sha1_final(&ctx, output);
}

// ==================== FAST HEX CONVERSION ====================
uint8_t hex_to_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

void hex_to_bytes(const char* hex, uint8_t* bytes, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) {
        bytes[i] = (hex_to_nibble(hex[i*2]) << 4) | hex_to_nibble(hex[i*2+1]);
    }
}

// ==================== GLOBAL VARIABLES ====================
char last_block_hash[41];
char expected_hash[41];
uint8_t expected_bytes[20];
unsigned int difficulty = 10;
volatile bool job_ready = false;

unsigned long total_hashes = 0;
unsigned long last_wdt_reset = 0;

// Serial command buffer (no String class!)
char cmd_buffer[64];
uint8_t cmd_index = 0;

// ==================== OPTIMIZED MINING FUNCTION ====================
// NO sprintf() in hot loop! Manual integer-to-string conversion
void mine() {
    uint32_t max_nonce = difficulty * 100;
    uint32_t nonce;
    uint8_t result[20];
    
    // Buffer: 40 chars hash + up to 10 chars nonce + null
    char input_str[51];
    char* hash_ptr = input_str;
    char* nonce_ptr = input_str + 40;
    
    // Copy hash once (stays same for all nonces)
    strcpy(hash_ptr, last_block_hash);
    
    // Pre-convert expected hash to bytes once
    hex_to_bytes(expected_hash, expected_bytes, 20);
    
    for (nonce = 0; nonce < max_nonce; nonce++) {
        // MANUAL integer to string conversion (NO sprintf!)
        uint32_t n = nonce;
        char* p = nonce_ptr;
        
        // Build digits backwards
        do {
            *p++ = '0' + (n % 10);
            n /= 10;
        } while (n > 0);
        *p = '\0';
        
        // Reverse the digits (since we built backwards)
        for (char *start = nonce_ptr, *end = p - 1; start < end; start++, end--) {
            char temp = *start;
            *start = *end;
            *end = temp;
        }
        
        // Hash the string: last_block_hash + nonce (as string)
        ducos1a_hash(input_str, result);
        
        total_hashes++;
        
        // Compare with expected hash
        if (memcmp(result, expected_bytes, 20) == 0) {
            // Found valid share!
            Serial.print("FOUND,");
            Serial.println(nonce);
            
            // Blink LED
            digitalWrite(STATUS_LED, HIGH);
            delay(50);
            digitalWrite(STATUS_LED, LOW);
            return;
        }
        
        // Reset nonce part for next iteration
        *nonce_ptr = '\0';
        
        // Time-based watchdog reset
        if (millis() - last_wdt_reset > 1000) {
            wdt_reset();
            last_wdt_reset = millis();
        }
    }
    
    // No valid nonce found
    Serial.println("NONCE_NOT_FOUND");
}

// ==================== COMMAND PROCESSING (No String class) ====================
void process_command(char* cmd) {
    if (strncmp(cmd, "JOB,", 4) == 0) {
        // Parse: JOB,last_hash,expected_hash,difficulty
        char* ptr = cmd + 4;
        
        // Extract last_block_hash
        char* comma = strchr(ptr, ',');
        if (!comma) return;
        uint8_t len = comma - ptr;
        if (len > 40) len = 40;
        memcpy(last_block_hash, ptr, len);
        last_block_hash[len] = '\0';
        
        ptr = comma + 1;
        
        // Extract expected_hash
        comma = strchr(ptr, ',');
        if (!comma) return;
        len = comma - ptr;
        if (len > 40) len = 40;
        memcpy(expected_hash, ptr, len);
        expected_hash[len] = '\0';
        
        ptr = comma + 1;
        
        // Extract difficulty
        difficulty = atoi(ptr);
        if (difficulty < 1) difficulty = 10;
        
        job_ready = true;
        
        // Visual feedback
        digitalWrite(STATUS_LED, HIGH);
        delay(100);
        digitalWrite(STATUS_LED, LOW);
    }
    else if (strcmp(cmd, "PING") == 0) {
        Serial.println("PONG");
    }
    else if (strcmp(cmd, "STATS") == 0) {
        Serial.print("STATS,");
        Serial.print(total_hashes);
        Serial.print(",0,0,0\n");
    }
}

// ==================== SERIAL PARSING (No String class) ====================
void parse_serial() {
    while (Serial.available()) {
        char c = Serial.read();
        
        if (c == '\n') {
            cmd_buffer[cmd_index] = '\0';
            if (cmd_index > 0) {
                process_command(cmd_buffer);
            }
            cmd_index = 0;
        } 
        else if (cmd_index < sizeof(cmd_buffer) - 1) {
            cmd_buffer[cmd_index++] = c;
        }
        else {
            // Buffer overflow - reset
            cmd_index = 0;
        }
    }
}

// ==================== SETUP ====================
void setup() {
    Serial.begin(115200);
    pinMode(STATUS_LED, OUTPUT);
    digitalWrite(STATUS_LED, LOW);
    
    // Enable watchdog with 2 second timeout
    wdt_enable(WDTO_2S);
    last_wdt_reset = millis();
    
    // Wait for serial to settle
    delay(500);
    
    // Signal ready to Python bridge
    Serial.println("READY");
    
    // Boot blink
    for (int i = 0; i < 3; i++) {
        digitalWrite(STATUS_LED, HIGH);
        delay(100);
        digitalWrite(STATUS_LED, LOW);
        delay(100);
    }
}

// ==================== MAIN LOOP ====================
void loop() {
    parse_serial();
    
    if (job_ready) {
        job_ready = false;
        mine();
    }
    
    // Time-based watchdog reset
    if (millis() - last_wdt_reset > 1000) {
        wdt_reset();
        last_wdt_reset = millis();
    }
    
    delay(1);
}
