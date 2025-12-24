/*
 * Short Program Description:
 * This file handles all audio generation for the project.
 * It sets up the audio system, updates voices each tick,
 * mixes them together, and sends the final 16-bit sample
 * out to the DAC over SPI.
 */

#include "FinalProject_audio.h"
#include "FinalProject_PianoKeys.h"
#include "FinalProject_ILED.h"
#include "FinalProject_assmlib.h"
#include "xc.h"
#include <math.h>


//Used to avoid division on the PIC24 as multiplication is faster
volatile const uint8_t mul[7] = {0, 255, 128, 85, 64, 51, 43};

//Holds the voices(note), 255 means there is no current voice
volatile uint8_t voices[MAX_NOTES] = {255, 255, 255, 255};

//Holds the envelope, meaning the volume that note makes 
volatile uint16_t env[MAX_NOTES] = {0, 0, 0, 0};

//Holds the current phase position of the note in question on the waveform look up table
volatile uint16_t phase[MAX_NOTES] = {0, 0, 0, 0};


// Phase step lookup for all notes
uint16_t phaseSteps[NUM_NOTES];

// This can be implemented later to change the waveform instead of a sinewave, it will create a different sound
uint16_t triTable[512];

/*
 *Creates Triangle waveform look up table, not used here, but can be implemented later for different sounds
 */
void buildTriangle(void) {
    for (int i = 0; i < 256; i++) {
        triTable[i] = 12 * i; // 0 to 3072
        triTable[511 - i] = 12 * i;
    }
}
/**
 * This creates a phase look up table for each note and how fast it should increment
 * up the wave table, low frequency notes increment slower while high increment faster
 * it uses the frequency formula: f = 440 * 2^((midi - 69) / 12), where midi is the
 * note in question for this we start with a C3 up to A6
 */
void generatePhaseTable(void) {
    for (int i = 0; i < NUM_NOTES; i++) {
        int midi = MIDI_START + i;

        double freq = 440.0 * pow(2.0, (midi - 69) / 12.0); // calculates freq of every note

        double step = (freq * PHASE_SCALE) / SAMPLE_RATE; // Calculates step of every note

        phaseSteps[i] = (uint16_t) (step + 0.5); // add 0.5 so it rounds to the closest int
    }
}

/**
 * This is a look up table for a sine wave that is 0 to 3072, I chose 3072 since
 * it is a 12 bit dac but don't want to accidently go above the limit of 4095
 * so i chose 3/4 of the max,
 * It was generated using DeepBlueMbedded Sine Lookup Table Generator
 * Source: https://deepbluembedded.com/sine-lookup-table-generator-calculator/  (accessed 8 Dec 2025)
 */
const uint16_t sineLookupTable[512] = {
    1536, 1555, 1574, 1593, 1611, 1630, 1649, 1668, 1687, 1705, 1724, 1743,
    1761, 1780, 1799, 1817, 1836, 1854, 1873, 1891, 1909, 1927, 1946, 1964,
    1982, 2000, 2018, 2036, 2053, 2071, 2089, 2106, 2124, 2141, 2158, 2176,
    2193, 2210, 2227, 2243, 2260, 2277, 2293, 2309, 2326, 2342, 2358, 2374,
    2389, 2405, 2420, 2436, 2451, 2466, 2481, 2496, 2510, 2525, 2539, 2553,
    2568, 2581, 2595, 2609, 2622, 2635, 2648, 2661, 2674, 2687, 2699, 2711,
    2723, 2735, 2747, 2758, 2770, 2781, 2792, 2803, 2813, 2824, 2834, 2844,
    2853, 2863, 2872, 2882, 2891, 2899, 2908, 2916, 2925, 2932, 2940, 2948,
    2955, 2962, 2969, 2976, 2982, 2988, 2994, 3000, 3006, 3011, 3016, 3021,
    3026, 3030, 3035, 3039, 3042, 3046, 3049, 3052, 3055, 3058, 3060, 3063,
    3065, 3066, 3068, 3069, 3070, 3071, 3072, 3072, 3072, 3072, 3072, 3071,
    3070, 3069, 3068, 3066, 3065, 3063, 3060, 3058, 3055, 3052, 3049, 3046,
    3042, 3039, 3035, 3030, 3026, 3021, 3016, 3011, 3006, 3000, 2994, 2988,
    2982, 2976, 2969, 2962, 2955, 2948, 2940, 2932, 2925, 2916, 2908, 2899,
    2891, 2882, 2872, 2863, 2853, 2844, 2834, 2824, 2813, 2803, 2792, 2781,
    2770, 2758, 2747, 2735, 2723, 2711, 2699, 2687, 2674, 2661, 2648, 2635,
    2622, 2609, 2595, 2581, 2568, 2553, 2539, 2525, 2510, 2496, 2481, 2466,
    2451, 2436, 2420, 2405, 2389, 2374, 2358, 2342, 2326, 2309, 2293, 2277,
    2260, 2243, 2227, 2210, 2193, 2176, 2158, 2141, 2124, 2106, 2089, 2071,
    2053, 2036, 2018, 2000, 1982, 1964, 1946, 1927, 1909, 1891, 1873, 1854,
    1836, 1817, 1799, 1780, 1761, 1743, 1724, 1705, 1687, 1668, 1649, 1630,
    1611, 1593, 1574, 1555, 1536, 1517, 1498, 1479, 1461, 1442, 1423, 1404,
    1385, 1367, 1348, 1329, 1311, 1292, 1273, 1255, 1236, 1218, 1199, 1181,
    1163, 1145, 1126, 1108, 1090, 1072, 1054, 1036, 1019, 1001, 983, 966,
    948, 931, 914, 896, 879, 862, 845, 829, 812, 795, 779, 763,
    746, 730, 714, 698, 683, 667, 652, 636, 621, 606, 591, 576,
    562, 547, 533, 519, 504, 491, 477, 463, 450, 437, 424, 411,
    398, 385, 373, 361, 349, 337, 325, 314, 302, 291, 280, 269,
    259, 248, 238, 228, 219, 209, 200, 190, 181, 173, 164, 156,
    147, 140, 132, 124, 117, 110, 103, 96, 90, 84, 78, 72,
    66, 61, 56, 51, 46, 42, 37, 33, 30, 26, 23, 20,
    17, 14, 12, 9, 7, 6, 4, 3, 2, 1, 0, 0,
    0, 0, 0, 1, 2, 3, 4, 6, 7, 9, 12, 14,
    17, 20, 23, 26, 30, 33, 37, 42, 46, 51, 56, 61,
    66, 72, 78, 84, 90, 96, 103, 110, 117, 124, 132, 140,
    147, 156, 164, 173, 181, 190, 200, 209, 219, 228, 238, 248,
    259, 269, 280, 291, 302, 314, 325, 337, 349, 361, 373, 385,
    398, 411, 424, 437, 450, 463, 477, 491, 504, 519, 533, 547,
    562, 576, 591, 606, 621, 636, 652, 667, 683, 698, 714, 730,
    746, 763, 779, 795, 812, 829, 845, 862, 879, 896, 914, 931,
    948, 966, 983, 1001, 1019, 1036, 1054, 1072, 1090, 1108, 1126, 1145,
    1163, 1181, 1199, 1218, 1236, 1255, 1273, 1292, 1311, 1329, 1348, 1367,
    1385, 1404, 1423, 1442, 1461, 1479, 1498, 1517
};


/**
 * This writes to the stereo dac, though we only use one channel here
 * @param value The value you are writing to the DAC
 * @param channel the channel in which you are writing to, there are two possible channels, 0 or 1
 *
 */
void DAC_Write(uint16_t value, uint8_t channel) {
    uint16_t cmd = 0;

    if (channel == 1)
        cmd |= 0x8000; //Selects VoutB if you choose to pick the other channel on the DAC

    cmd |= 0x3000; // Sets BUF=0, GA=1, SHDN=1
    cmd |= (value & 0x0FFF);

    CS_LAT = 0; // CS low

    SPI1BUF = cmd;

    while (SPI1STATbits.SPITBF);
    while (!SPI1STATbits.SRMPT);

    CS_LAT = 1; // CS high
}

/**
 * Init's the SP1 to work and is used for the DAC
 */
void SPI1_Init(void) {
    SPI1STATbits.SPIEN = 0;

    IFS0bits.SPI1IF = 0;
    SPI1STATbits.SPIROV = 0;

    SPI1CON1 = 0x053B; // 16-bit, CKP=0, CKE=1, SMP=0, master
    SPI1CON2 = 0x0001; // SPIBEN = 1

    SPI1STATbits.SPIEN = 1;
}
/**
 * Sets peripherals to certain pins so RB7 sets to SPI1:SCK1OUT, and RB3 to SPI1:SDO1
 */
void PPS_Init(void) {
    __builtin_write_OSCCONL(OSCCON & 0xbf);

    RPOR3bits.RP7R = 0x0008;
    RPOR1bits.RP3R = 0x0007;
    __builtin_write_OSCCONL(OSCCON | 0x40);
}

/**
 * Sets up timer3 so there is an interupt every 1/12000th of a second
 */
void Timer3_Init(void) {
    T3CONbits.TON = 0;
    T3CONbits.TCS = 0;
    T3CONbits.TCKPS = 0; 

    TMR3 = 0;
    PR3 = 1332; //12khz
    IFS0bits.T3IF = 0;
    IEC0bits.T3IE = 1;

    T3CONbits.TON = 1;
}
/**
 * The interrupt routine for timer3, every 1/12000th of a second it returns the waveform position and
 * sends it the dac
 */
void __attribute__((__interrupt__, no_auto_psv)) _T3Interrupt(void) {
    IFS0bits.T3IF = 0;

    uint16_t sample = PolyMix();

    DAC_Write(sample, 0);
}
/**
 * This is the polyphony generator, it checks the voices and the envelope, 
 * if the envelope is = 0 it turns of that voice
 * if the voice is empty, it doesn't count it for the calculation, otherwise it add's each notes phase in the lookup table
 * together as well as the amount of noise it should make then divides it by the total amount of notes present
 * when working with the timer3 interupt it creates wither a single note or polyphony
 * @return a combination of notes in their certain phases which creates a wave that will sound like multiple notes
 */
uint16_t PolyMix(void) {
    int32_t mix = 0;
    uint8_t count = 0;
    
    //Used to check every note
    for (int i = 0; i < MAX_NOTES; i++) {
        
        // if i isn't a note skip it
        if (voices[i] == 255){
            continue;
        }

        // if env is 0, remove the voice, then continue
        if (env[i] == 0) {
            voices[i] = 255;
            continue;
        }

        // If the note is dying, decay it
        if (env[i] < 65535) {
            if (env[i] > DECAY_STEP) {
                env[i] -= DECAY_STEP;
            }
            else {
                env[i] = 0;
            }
        }

        // Move this voice forward in its waveform and read its sample
        phase[i] += phaseSteps[voices[i]];
        
        // Below is used because we need to convert a 16-bit phase to 9-bit table index
        uint16_t idx = phase[i] >> 7;
        
        // Convert a 0 to 3072 sine to -1536 to +1536 so we can mix voices corectly
        int32_t v = (int32_t) sineLookupTable[idx] - 1536;

        // Apply envelope volume
        v = (v * env[i]) >> 16;
        
       // Add the final mixed value as a portion of the final sample
        mix += v;
        count++;
    }
    // If there are no notes, set the sample as a the middle
    if (count == 0)
        return 1536;

    // This method is used to avoid dividing in C since it is quite slow and polyMix needs to be fast
    mix = (mix * mul[count]) >> 8;
    
    //Turn the mixed note into a unsigned 16 bit int instead of 32 bit after all the math is complete
    return (uint16_t) (mix + 1536);
}

/**
 * Choses which voice to take
 * @return If there is a free voice it returns the array number of it, if there are none
 * it returns the quietest voice, if all voices have the same volume, it returns 0
 */
uint8_t AllocateVoice(void)
{
    //Checks if any note is empty, if so return that spot in the array
    for (uint8_t i = 0; i < MAX_NOTES; i++){
        if (voices[i] == 255){
            return i;
        }
    }
    
    uint8_t best = 0;
    uint16_t minE = env[0];
    // Tries to find the note with the lowest volume, once found returns the postion of the array for it
    // If not found returns the first postition of the array
    for (uint8_t i = 1; i < MAX_NOTES; i++){
        if (env[i] < minE) {
            minE = env[i];
            best = i;
        }
    }

    return best;
}

/**
 * This turns a note on and places it within voices[]
 * @param noteIndex This is which note is supposed to place for example C3
 */
void NoteOn(uint8_t noteIndex) {
    //First checks if that note is currently on and is decaying, if so set it so it is no longer decaying
    // then put the volume to max
    for (uint8_t i = 0; i < MAX_NOTES; i++) {
        if (voices[i] == noteIndex) {

            if (env[i] > 2000) {
                phase[i] = 0; 
                env[i] = 65535; 
            }
            return;
        }
    }
    
    // Finds a suitable place to put the new note in the voices array
    uint8_t v = AllocateVoice();

    voices[v] = noteIndex;
    phase[v] = 0;
    env[v] = 65535;
}

/**
 * If it no longer detects that note it allows it to start decaying within PolyMix, which then allows
 * it to soon after turn off within PolyMix
 * @param noteIndex The note that will be turned off
 */
void NoteOff(uint8_t noteIndex) {
    //Looks for the note in the array, then starts the decay process
    for (uint8_t i = 0; i < MAX_NOTES; i++) {
        if (voices[i] == noteIndex) {
            if (env[i] == 65535) {
                env[i]--;
            }
            return;
        }
    }
}
/**
 * Checks if any of the voices are on, mainy used to check if the octave is allowed to be changed yet
 * @return either 1 indicating that yes at least one voice is on, or 0 meaning no voices are on
 */
int AnyVoicesActive(void) {
    //Looks through the voices array
    for (uint8_t i = 0; i < MAX_NOTES; i++){
        if (voices[i] != 255 && env[i] > 0)
            return 1;
    }

    return 0;
}

/**
 * Used to check the current keyboard and which notes that should be played or should decay
 */
void ProcessNoteEvents(void)
{
    for (int i = 0; i < 16; i++) {
        // ignore 13,14 since they are octave keys
        if (i == 13 || i == 14) {
        }
            // This means the note is on
        else if (keyState[i] && !prevKeyState[i]) {
            int note = ConvertButtonToNote(i);
            NoteOn(note);
        }
            //This means the note is off 
        else if (!keyState[i] && prevKeyState[i]) {
            int note = ConvertButtonToNote(i);
            NoteOff(note);
        }
    }
}

/**
 * Start-up sound for the piano
 */
void PlayBootSound(void) {
    int notes[3] = {0, 4, 7}; 

    for (int i = 0; i < 3; i++) {
        uint8_t n = notes[i] + octave_level * 12;
        NoteOn(n);

        delay(400);
        NoteOff(n);

        delay(100);
    }
    NoteOn(0 + octave_level * 12);
    NoteOn(4 + octave_level * 12);
    NoteOn(7 + octave_level * 12);
    delay(400);
    NoteOff(0 + octave_level * 12);
    NoteOff(4 + octave_level * 12);
    NoteOff(7 + octave_level * 12);
}
