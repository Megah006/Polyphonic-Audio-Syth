/*
 * Short Program Description:
 * This file handles all system setup and the main loop for the synth.
 * It initializes the keypad, LEDs, DAC/SPI, timers, and audio tables.
 * The main loop scans the keypad, handles octave changes, and sends
 * note events to the audio engine.
 */

#pragma config ICS = PGx1
#pragma config FWDTEN = OFF
#pragma config GWRP = OFF
#pragma config GCP = OFF
#pragma config JTAGEN = OFF
#pragma config I2C1SEL = PRI
#pragma config IOL1WAY = OFF
#pragma config OSCIOFNC = ON
#pragma config FCKSM = CSECME
#pragma config FNOSC = FRCPLL

#include "xc.h"
#include <stdint.h>
#include <math.h>
#include "FinalProject_PianoKeys.h"
#include "FinalProject_ILED.h"
#include "FinalProject_Audio.h"
#include "FinalProject_assmlib.h"

/**
 * Sets up everything the piano needs before main runs. It puts the CPU at 16MHz, makes all
 * pins digital, and initializes the keypad and iLED. It also configures the DAC by setting
 * up PPS and SPI1, builds the audio lookup tables, and starts Timer3 for the audio ISR.
 */
void setup(void) { //setup.c
    CLKDIVbits.RCDIV = 0; // make 16MHz
    AD1PCFG = 0x9fff; // make all pins digital, not analog.
    
    initPianoKey();
    initILED();
    
    CS_TRIS = 0;
    CS_LAT = 1;

    PPS_Init();
    SPI1_Init();
    generatePhaseTable();
    buildTriangle(); //Optional set up later if you want to use different lookup tables
    Timer3_Init();
    for(int i= 0 ; i<16; i++){
        keyState[i] = 0;
        prevKeyState[i] = 0;
}
}



int main(void) {
    setup();
    
    //Sets the octave color of the ILED
    uint8_t Oct_ILED = octave_level * 51;
    writePacCol(Wheel(Oct_ILED));
    
    //Plays a little boot up sound
    PlayBootSound();

    while(1){
        ScanKeys(); // Scans the current state of the keys

       
        if (!AnyVoicesActive()) { // Check if any notes are active, if they aren't then allow the octave to change
            int oct = GetOctaveEvent();
            if (oct == 1){ // This means increase the octave
                octave_level++;
                Oct_ILED = octave_level * 51;
                writePacCol(Wheel(Oct_ILED));
            }

            if (oct == -1){ // This means decrease the octave
                octave_level--;
                Oct_ILED = octave_level * 51;
                writePacCol(Wheel(Oct_ILED));
            }
        }
        if (octave_level < 0){// If the octave is below 0, wrap around
            octave_level = 4;
        }
        if (octave_level > 4){//If the octave is above 4, wrap around
            octave_level = 0;
        }

        ProcessNoteEvents(); // converts the key presses to NoteOn/NoteOff

        // save state for next iteration of the while loop
        for (int i = 0; i < 16; i++) {
            prevKeyState[i] = keyState[i];
        }
    }
    return 0;
}