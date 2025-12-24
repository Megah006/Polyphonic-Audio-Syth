/*
 * Short Program Description: Drives the indicator LED used in the project.
 * Creates the delay, the low-level RGB bit output, the color packing/unpacking, and a color-wheel 
 * helper to display octave level.
 */

#include "xc.h"
#include "FinalProject_ILED.h"
#include "FinalProject_assmlib.h"
#include "FinalProject_PianoKeys.h"

#define PERIOD 5

/**
 * Gives a delay of n>0 milliseconds long.
 * @param delay_in_ms, the length of the delay in ms
 */
void delay(unsigned int delay_in_ms) {
    while (delay_in_ms-- > 0) {
        for (int i = 0; i < 1000; i++) {
            delay1us();
        }
    }
}

/*
 * Initializes the ILED hardware output pin.
 */
void initILED(void){
    TRISAbits.TRISA4 = 0;
    LATAbits.LATA4 = 0;
}

/* 
 * Sends a 24-bit RGB color to the ILED.
 * r: 8-bit red intensity value
 * g: 8-bit green intensity value
 * b: 8-bit blue intensity value
 */
void writeColor(uint8_t r, uint8_t g, uint8_t b){  
    uint8_t mask;

    // Send 8 bits of GREEN, MSB first
    for (mask = 0x80; mask != 0; mask >>= 1){
        if(r & mask){
            write_1();      // output a logic '1' bit
        }
        else{
            write_0();      // output a logic '0' bit
        }
    }

    // Send 8 bits of RED, MSB first
    for (mask = 0x80; mask != 0; mask >>= 1){
        if(g & mask){
            write_1();
        }
        else{
            write_0();
        }
    }

    // Send 8 bits of RED, MSB first
    for (mask = 0x80; mask != 0; mask >>= 1){
        if(b & mask){
            write_1();
        }
        else{
            write_0();
        }
    }
    
    // slight delay to make sure the color is sent correctly
    delay(1);
}

/* 
 * Generates a RGB color from a 0 to 255 wheel position.
 * WheelPos: position on the color wheel (0 to 255)
 * return: 32-bit packed RGB color corresponding to WheelPos
*/
uint32_t Wheel(uint8_t WheelPos){ 
    WheelPos = 255 - WheelPos;
    
    if(WheelPos < 85) {
        return packColor(255 - WheelPos * 3, 0, WheelPos * 3);
    }
    if(WheelPos < 170) {
        WheelPos -= 85;
        return packColor(0, WheelPos * 3, 255 - WheelPos * 3);
    }
    WheelPos -= 170;
    
    return packColor(WheelPos * 3, 255 - WheelPos * 3, 0);
}

/* 
 * Packs separate 8-bit RGB values into a single 32-bit color word.
 * Red: red component (0 to 255)
 * Grn: green component (0 to 255)
 * Blu: blue component (0 to 255)
 * return: 32-bit packed RGB color in 0xRRGGBB format
 */

uint32_t packColor(uint8_t Red, uint8_t Grn, uint8_t Blu){ 
    unsigned long int RGBval = 0;
    RGBval = ((long) Red << 16) | ((long) Grn << 8) | ((long) Blu);
    
    return RGBval;
}

/* 
 * Extracts the 8-bit red component from a packed 32-bit color.
 * RGBval: 32-bit packed RGB color in 0xRRGGBB format
 * return: 8-bit red component of RGBval
*/
uint8_t getR(uint32_t RGBval){ 
    return (uint8_t) (RGBval >> 16);
}

/* 
 * Extracts the 8-bit green component from a packed 32-bit color.
 * RGBval: 32-bit packed RGB color in 0xRRGGBB format
 * return: 8-bit green component of RGBval
*/
uint8_t getG(uint32_t RGBval){  
    return  (uint8_t) (RGBval >> 8);
}

/* 
 * Extracts the 8-bit blue component from a packed 32-bit color.
 * RGBval: 32-bit packed RGB color in 0xRRGGBB format
 * return: 8-bit blue component of RGBval
 */
uint8_t getB(uint32_t RGBval){  
    return (uint8_t) (RGBval >> 0);
}

/* 
 * Writes a packed 32-bit RGB color value to the ILED after unpacking it.
 * PackedColor: 32-bit packed RGB color in 0xRRGGBB format
 */
void writePacCol(uint32_t PackedColor){ 
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    
    r = getR(PackedColor);
    g = getG(PackedColor);
    b = getB(PackedColor);

    delay(PERIOD);
    writeColor(r,g,b);
    delay(PERIOD);
}

