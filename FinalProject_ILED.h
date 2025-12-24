/*
 * Short Program Description: Where the function declarations for the ILED are stored.
 */

#include "xc.h"

#ifndef FINALPROJECT_ILED_H
#define	FINALPROJECT_ILED_H

#ifdef	__cplusplus
extern "C" {
#endif
    //delay function
    void delay(unsigned int delay_in_ms);
    //Init functions 
    void initILED(void);
    
    //Color to the ILED functions
    void writeColor(uint8_t r, uint8_t g, uint8_t b);
    uint32_t Wheel(uint8_t WheelPos);
    uint32_t packColor(uint8_t Red, uint8_t Grn, uint8_t Blu);
    void writePacCol(uint32_t PackedColor);
    uint8_t getR(uint32_t RGBval);
    uint8_t getG(uint32_t RGBval);
    uint8_t getB(uint32_t RGBval);

#ifdef	__cplusplus
}
#endif

#endif	/* FINALPROJECT_ILED_H */
