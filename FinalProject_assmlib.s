/*
 * Short Program Description: Provides timing-critical assembly helpers for the piano project.
 * _write_0 and _write_1 generate precisely timed pulses on the ILED data pin to encode a '0' 
 * or '1' bit for the one-wire LED protocol. _delay1us implements a 1 �s delay.
 */
    
.include "xc.inc"

.text                       ;BP (put the following data in ROM(program memory))

; This is a library, thus it can *not* contain a _main function: the C file will
; define main().  However, we will need a .global statement to make available ASM
; functions to C code.
; All functions utilized outside of this file will need to have a leading 
; underscore (_) and be included in a comment delimited list below.
.global _write_0, _write_1, _delay1us


_write_0:
    nop
    nop
    nop
    BSET LATA, #0x4
    repeat #3
    nop
    BCLR LATA, #0x4
    nop
    nop
    nop
    return
    
_write_1:
    nop
    nop
    BSET LATA, #0x4
    repeat #9
    nop
    BCLR LATA, #0x4
    return

_delay1us:
    repeat #10
    nop
    return




