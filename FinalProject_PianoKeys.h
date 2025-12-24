/*
 * Final Project
 * Short Program Description: Where the function declarations for the Piano Keys are stored.
 */

#include "xc.h"

#ifndef FINALPROJECT_PIANOKEYS_H
#define FINALPROJECT_PIANOKEYS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

    // key state arrays
    extern uint8_t keyState[16];
    extern uint8_t prevKeyState[16];

    // current octave
    extern volatile int8_t octave_level;

    #define MIN_OCTAVE 0
    #define MAX_OCTAVE 4

    // read the keypad
    void initPianoKey(void);
    void ScanKeys(void);

    // ghost key suppression
    void SuppressGhostKeys(void);

    // octave buttons
    int GetOctaveEvent(void);

    // convert keypad to semitone (with octave)
    int ConvertButtonToNote(int key);



#ifdef __cplusplus
}
#endif

#endif

