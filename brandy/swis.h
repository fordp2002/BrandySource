/*
 * swis.h - numbers of the RISC OS system calls that Brandy uses
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef SWIS_H
#define SWIS_H

#define OS_WriteC 0x00
#define OS_Write0 0x02
#define OS_NewLine 0x03
#define OS_ReadC 0x04
#define OS_CLI 0x05
#define OS_Byte 0x06
#define OS_Word 0x07
#define OS_File 0x08
#define OS_Args 0x09
#define OS_BGet 0x0A
#define OS_BPut 0x0B
#define OS_GBPB 0x0C
#define OS_Find 0x0D
#define OS_ReadLine 0x0E
#define OS_GetEnv 0x10
#define OS_Mouse 0x1C
#define OS_ReadVduVariables 0x31
#define OS_ReadPoint 0x32
#define OS_SWINumberFromString 0x39
#define OS_ReadMonotonicTime 0x42
#define OS_Plot 0x45
#define OS_WriteN 0x46
#define OS_ScreenMode 0x65
#define OS_ReadLine32 0x7D
#define OS_WriteI 0x100
#define Sound_Configure 0x40140
#define Sound_Enable 0x40141
#define Sound_Stereo 0x40142
#define Sound_AttachNamedVoice 0x4018A
#define Sound_QTempo 0x401C5
#define Sound_QBeat 0x401C6
#define ColourTrans_SetGCOL 0x40743
#define ColourTrans_ReturnGCOL 0x40742
#define ColourTrans_WritePalette 0x4075D
#define ColourTrans_SetColour 0x4075E
#define ColourTrans_SetTextColour 0x40761

#endif
