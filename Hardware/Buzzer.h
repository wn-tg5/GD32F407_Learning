#ifndef __BUZZER_H__
#define __BUZZER_H__

#include "gd32f4xx.h"

//typedef uint8_t  u8;
//typedef int8_t   int8;

#define int8      int8_t 

#define u8       uint8_t 
#define u16      uint16_t 

// L -> low
#define	L1	1
#define	L2	2
#define	L3	3
#define	L4	4
#define	L5	5
#define	L6	6
#define	L7	7

#define N0 0

// N -> Normal
#define	N1	L1 + 7
#define	N2	L2 + 7
#define	N3	L3 + 7
#define	N4	L4 + 7
#define	N5	L5 + 7
#define	N6	L6 + 7
#define	N7	L7 + 7

// H -> High
#define	H1	N1 + 7
#define	H2	N2 + 7
#define	H3	N3 + 7
#define	H4	N4 + 7
#define	H5	N5 + 7
#define	H6	N6 + 7
#define	H7	N7 + 7

#define BUZZER  P34

void Buzzer_init();

void Buzzer_play(u16 hz_value);

void Buzzer_beep(u16 tone);

void Buzzer_stop(void);
#endif