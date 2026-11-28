#ifndef FILES_H
#define FILES_H

#include <stddef.h>
#include "compat_stdint.h"

char* LoadRawTextFileToBuffer(char* FileName, int32_t* byteCount);
int32_t File_LoadToBuffer(char* FileName, void** outPointer, int32_t size);
uint32_t LoadFileToFixedBuffer(char* filePath, void* targetBuffer, int32_t maxBufferSize);
void WriteBufferToFile(char* FileName, void* Buffer, size_t ElementSize);
void AppendBufferToFile(char* FileName, void* Buffer, size_t ElementSize);
void TruncateOrTouchFile(char* FileName);
void File_SetCurrentGlobalReaderFile(char* FileName);
void File_Close();
void File_SkipBytes(int32_t Offset);
void File_Read(void* Buffer, size_t ElementSize);
void File_ScanUntilMatch(char* pStr);
int32_t Mission_ParseIntegerToken();
void File_ReadStringToken(char* outBuffer, int32_t maxBufferSize, char delimiter);

#endif