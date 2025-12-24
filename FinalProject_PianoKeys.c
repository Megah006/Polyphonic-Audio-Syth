/*
* Short Program Description: Handles all input from the 4�4 keypad. This module
* sets up the matrix hardware, scans the rows and columns to detect key presses,
* maps the keypad layout to logical key numbers, and converts those keys into
* semitone values based on the current octave. It also tracks previous key states,
* filters out ghost keys, and provides clean NoteOn/NoteOff events for the audio syth.
 */

#include "xc.h"
#include "FinalProject_PianoKeys.h"
#include "FinalProject_assmlib.h"

// Current state of all 16 keys. 1 = pressed, 0 = not pressed.
uint8_t keyState[16];

// Previous scan's key states. Lets us detect new presses vs holds.
uint8_t prevKeyState[16];

//
volatile int8_t octave_level = 1;

// Maps each row/column position in the matrix to a logical key number (1 to 15).
// The keypad isn't wired in order, so this table straightens it out. Depending
// on how you wire the keyboard this will need to be edited, a image of our wiring will be
// linked in the report.
static volatile int keysScan[4][4] = {
    {1, 3, 5, 6},
    {8, 10, 12, 13},
    {14, 2, 4, 7},
    {9, 11, 15, 15}
};

// Maps logical key numbers (0 to 15) to semitone values. NoteOn/NoteOff works
// with key indices 0 to 15, not 1 to 16, so special keys use negative values:
// -2 = octave up, -3 = octave down, -1 = non-note / dead key.
static const int keyToSemitone[16] = {
    -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -2, -3, -1
};

/**
 * Sets up the keypad hardware. RA0 to RA3 are the column inputs with pull-ups,
 * and RB12 to RB15 are the row outputs that we drive low one at a time.
 */
void initPianoKey(void) {
    TRISA = TRISA | 0x000F;
    TRISB = TRISB & 0x0FFF;

    CNPU1bits.CN2PUE = 1; //Turn on pull-up resistor on the pin RA0,
    CNPU1bits.CN3PUE = 1; //Turn on pull-up resistor on the pin RA1,
    CNPU2bits.CN30PUE = 1; //Turn on pull-up resistor on the pin RA2,
    CNPU2bits.CN29PUE = 1; //Turn on pull-up resistor on the pin RA3,
}

/**
 * Reads the 4�4 matrix by pulling each row low and checking the column pins.
 * Returns a 16-bit value showing which keys are pressed (active-high).
 */
unsigned int readPianoKeyRAW(void) {
    int PianoKeyRow1 = 0; //Stores the read values of each column after a single row is set LOW
    int PianoKeyRow2 = 0;
    int PianoKeyRow3 = 0;
    int PianoKeyRow4 = 0;

    unsigned int packed4RowPianoKey = 0; //Stores all the read values


    LATBbits.LATB12 = 0; //Sets row 1 to LOW while keeping the others high
    LATBbits.LATB13 = 1;
    LATBbits.LATB14 = 1;
    LATBbits.LATB15 = 1;
    delay1us();
    PianoKeyRow1 = PORTA & 0x000F; //Stores the value read from PORTA(3:0)

    LATBbits.LATB12 = 1; //Sets row 2 to LOW while keeping the others high
    LATBbits.LATB13 = 0;
    LATBbits.LATB14 = 1;
    LATBbits.LATB15 = 1;
    delay1us();

    PianoKeyRow2 = PORTA & 0x000F; //Stores the value read from PORTA(3:0)

    LATBbits.LATB12 = 1; //Sets row 3 to LOW while keeping the others high
    LATBbits.LATB13 = 1;
    LATBbits.LATB14 = 0;
    LATBbits.LATB15 = 1;
    delay1us();


    PianoKeyRow3 = PORTA & 0x000F; //Stores the value read from PORTA(3:0)

    LATBbits.LATB12 = 1; //Sets row 4 to LOW while keeping the others high
    LATBbits.LATB13 = 1;
    LATBbits.LATB14 = 1;
    LATBbits.LATB15 = 0;
    delay1us();

    PianoKeyRow4 = PORTA & 0x000F; //Stores the value read from PORTA(3:0)

    //Packs all the read values and switches from Active-Low to Active-high
    packed4RowPianoKey = ~((PianoKeyRow1 << 12) | (PianoKeyRow2 << 8) | (PianoKeyRow3 << 4) | (PianoKeyRow4 << 0));

    return packed4RowPianoKey;
}
/**
 * Takes the raw keypad readout and updates keyState[]. It also runs the
 * ghost-key filter and disables octave buttons while notes are playing.
 */
void ScanKeys(void) {
    unsigned int raw = readPianoKeyRAW();

    // reset key states
    for (int i = 0; i < 16; i++) {
        keyState[i] = 0;
    }

    // unpack the 4 row reads
    uint8_t rowBits[4];
    rowBits[0] = (raw >> 12) & 0xF;
    rowBits[1] = (raw >> 8) & 0xF;
    rowBits[2] = (raw >> 4) & 0xF;
    rowBits[3] = (raw >> 0) & 0xF;

    // map rows/cols to logical key numbers
    for (int r = 0; r < 4; r++) {
        uint8_t b = rowBits[r];
        for (int c = 0; c < 4; c++) {
            if (b & (1 << c)) {
                keyState[ keysScan[r][c] ] = 1;
            }
        }
    }

    // ghost suppression: clear the 4th key in any 2x2 rectangle
    SuppressGhostKeys();
    // block octave keys while notes are sounding
    if (AnyVoicesActive()) {
        keyState[13] = 0;
        keyState[14] = 0;
    }
}
/**
 * In a matrix keypad, holding three keys in a square can back-feed the row and
 * column lines and make the fourth key look pressed even though it isn't.
 * Since the board has no diodes, we detect the 3 keys in a 2�2 block pattern
 * and remove the fourth one so ghost keys don't trigger notes,
 * worst case it turns off all the keys to prevent code from breaking.
 */
void SuppressGhostKeys(void) {
    // Check every possible 2x2 block in the 4x4 keypad
    for (int rowTop = 0; rowTop < 3; rowTop++) {
        for (int rowBottom = rowTop + 1; rowBottom < 4; rowBottom++) {
            for (int colLeft = 0; colLeft < 3; colLeft++) {
                for (int colRight = colLeft + 1; colRight < 4; colRight++) {

                    // Get the four keys in this 2x2 block
                    int topLeftKey = keysScan[rowTop][colLeft];
                    int topRightKey = keysScan[rowTop][colRight];
                    int bottomLeftKey = keysScan[rowBottom][colLeft];
                    int bottomRightKey = keysScan[rowBottom][colRight];

                    // If three corners are pressed, the fourth becomes a ghost press
                    if (keyState[topLeftKey] &&
                            keyState[topRightKey] &&
                            keyState[bottomLeftKey]) {

                        // Clear the ghost key so it doesn't trigger a note
                        keyState[bottomRightKey] = 0;
                    }
                }
            }
        }
    }
}
/**
 * Checks if the octave up or octave down key was just pressed.
 * @return +1 if octave up was pressed,
 * -1 if octave down was pressed,
 *0 if neither key changed this scan.
 */
int GetOctaveEvent(void) { //piano.c
    if (keyState[13] && !prevKeyState[13]) return 1;
    if (keyState[14] && !prevKeyState[14]) return -1;
    return 0;
}

/**
 * Converts a logical key index (1 to 16) into a semitone value based on
 * the current octave level. Keys mapped to negative numbers are special
 * keys (octave buttons or dead key) and are ignored.
 * @param key The logical key number from 1 to 16.
 * @return The semitone value if this is a valid musical key, or -1 for non-note keys.
 */
int ConvertButtonToNote(int key) { //piano.c
    int semi = keyToSemitone[key];

    // ignore octave keys and dead key
    if (semi < 0)
        return -1;

    return semi + octave_level * 12;
}


