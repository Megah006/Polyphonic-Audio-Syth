/*
 * Short Program Description: Where the function declarations for the Audio are stored.
 */


#include <xc.h> // include processor files - each processor file is guarded.  

#ifndef FINALPROJECT_AUDIO_H
#define FINALPROJECT_AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

    // All defintions for the audio file
    #define SAMPLE_RATE     12000
    #define PHASE_SCALE     65536.0
    #define NUM_NOTES       60
    #define MAX_NOTES       4
    #define SAMPLE_RATE     12000
    #define DECAY_STEP      48
    #define MIDI_START      48
    #define CS_LAT     LATBbits.LATB5
    #define CS_TRIS    TRISBbits.TRISB5

    // Public audio state
    extern volatile uint16_t env[4];
    extern volatile uint8_t voices[4];
    extern volatile uint16_t phase[4];
    extern uint16_t phaseSteps[NUM_NOTES];

    // Init functions
    void PPS_Init(void);
    void SPI1_Init(void);
    void Timer3_Init(void);
    void generatePhaseTable(void);
    void buildTriangle(void);

    // Audio creation
    uint16_t PolyMix(void);
    uint8_t AllocateVoice(void);
    void NoteOn(uint8_t note);
    void NoteOff(uint8_t note);
    int AnyVoicesActive(void);
    void ProcessNoteEvents(void);
    // Boot-up sound
    void PlayBootSound(void);

#ifdef __cplusplus
}
#endif

#endif  /* FINALPROJECT_AUDIO_H */

