#include "files.h"
#include "system.h"
#include "mempool.h"
#include <stdio.h>
#include <stdlib.h>

FILE* g_pCurrentFileHandle;
int g_IsFileOpen = 0;

//----- (00405450) --------------------------------------------------------
char* LoadRawTextFileToBuffer(char* FileName, int32_t* byteCount)
{
    int32_t fileSize;
    FILE* sizeStream;
    int32_t originalPosition;
    void* buffer;
    FILE* readStream;

    sys_strcpy_to_global_buffer(FileName);
    sizeStream = fopen(FileName, "rb");
    if (!sizeStream)
        sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 6, 0);
    originalPosition = ftell(sizeStream);
    if (originalPosition == -1)
        sys_FatalEngineError(ERR_FTELL_ERROR, 7, 0);
    if (fseek(sizeStream, 0, 2))
        sys_FatalEngineError(ERR_FSEEK_ERROR, 7, 0);
    fileSize = ftell(sizeStream);
    if (fileSize == -1)
        sys_FatalEngineError(ERR_FTELL_ERROR, 7, 0);
    if (fseek(sizeStream, originalPosition, 0))
        sys_FatalEngineError(ERR_FSEEK_ERROR, 7, 0);
    *byteCount = fileSize;
    if (fclose(sizeStream))
        sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 6, 0);
    buffer = sys_malloc(*byteCount);
    readStream = fopen(FileName, "rb");
    if (!readStream)
    {
        free(buffer);
        sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 6, 0);
    }
    if (fread(buffer, *byteCount, 1u, readStream) != 1)
    {
        free(buffer);
        fclose(readStream);
        sys_FatalEngineError(ERR_READ_FAILURE, 6, 0);
    }
    if (fclose(readStream))
    {
        free(buffer);
        sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 6, 0);
    }
    return (char*)buffer;
}

//----- (004055C0) --------------------------------------------------------
int32_t File_LoadToBuffer(char* FileName, void** outPointer, int32_t size)
{
    int32_t startPos;
    uint32_t fileSize;
    FILE* fp;
    void* buffer;

    sys_strcpy_to_global_buffer(FileName);

    fp = fopen(FileName, "rb");
    if (!fp)
    {
        return -1;
    }

    startPos = ftell(fp);
    if (startPos == -1)
    {
        sys_FatalEngineError(ERR_FTELL_ERROR, 7, 0);
    }

    if (fseek(fp, 0, SEEK_END) != 0)
    {
        sys_FatalEngineError(ERR_FSEEK_ERROR, 7, 0);
    }

    fileSize = ftell(fp);
    if (fileSize == -1)
    {
        sys_FatalEngineError(ERR_FTELL_ERROR, 7, 0);
    }

    if (fseek(fp, startPos, SEEK_SET) != 0)
    {
        sys_FatalEngineError(ERR_FSEEK_ERROR, 7, 0);
    }

    if (fclose(fp) != 0)
    {
        return -3;
    }

    if (!size)
    {
        buffer = sys_malloc(fileSize + 1);
    }
    else
    {
        if ((int32_t)(fileSize + 1) > size)
        {
            sys_FatalEngineError(155, -23, fileSize - size + 1);
        }
        buffer = *outPointer;
    }

    fp = fopen(FileName, "rb");
    if (!fp)
    {
        if (!size)
        {
            free(buffer);
        }
        return -1;
    }

    if (fread(buffer, fileSize, 1, fp) != 1)
    {
        if (!size)
        {
            free(buffer);
        }
        fclose(fp);
        return -2;
    }

    if (fclose(fp) != 0)
    {
        if (!size)
        {
            free(buffer);
        }
        return -3;
    }

    *outPointer = buffer;
    ((char*)buffer)[fileSize] = 0;
    return 0;
}

//----- (00405750) --------------------------------------------------------
uint32_t LoadFileToFixedBuffer(char* filePath, void* targetBuffer, int32_t maxBufferSize)
{
    int32_t fileSize;
    FILE* file;
    int32_t originalPosition;

    sys_strcpy_to_global_buffer(filePath);
    file = fopen(filePath, "rb");
    if (!file)
        sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 28, 0);
    originalPosition = ftell(file);
    if (originalPosition == -1)
        sys_FatalEngineError(ERR_FTELL_ERROR, 7, 0);
    if (fseek(file, 0, 2))
        sys_FatalEngineError(ERR_FSEEK_ERROR, 7, 0);
    fileSize = ftell(file);
    if (fileSize == -1)
        sys_FatalEngineError(ERR_FTELL_ERROR, 7, 0);
    if (fseek(file, originalPosition, 0))
        sys_FatalEngineError(ERR_FSEEK_ERROR, 7, 0);
    if (fileSize > maxBufferSize)
    {
        fclose(file);
        sys_FatalEngineError(ERR_FILE_TOO_LARGE, 28, fileSize - maxBufferSize);
    }
    if (fread(targetBuffer, fileSize, 1u, file) != 1)
    {
        fclose(file);
        sys_FatalEngineError(ERR_READ_FAILURE, 28, 0);
    }
    if (fclose(file))
        sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 28, 0);
    return fileSize;
}

//----- (00405870) --------------------------------------------------------
void WriteBufferToFile(char* FileName, void* Buffer, size_t ElementSize)
{
    FILE* v3; // esi

    sys_strcpy_to_global_buffer(FileName);
    if (!ElementSize)
        sys_FatalEngineError(ERR_WRITING_ZERO_BYTES_TO_FILE, 55, 0);
    v3 = fopen(FileName, "wb");
    if (!v3)
        sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 55, 0);
    if (fwrite(Buffer, ElementSize, 1u, v3) != 1)
    {
        fclose(v3);
        sys_FatalEngineError(ERR_WRITE_FAILURE_ON_FILE, 55, 0);
    }
    if (fclose(v3))
        sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 55, 0);
}

//----- (00405910) --------------------------------------------------------
void AppendBufferToFile(char* FileName, void* Buffer, size_t ElementSize)
{
    FILE* v3; // esi

    sys_strcpy_to_global_buffer(FileName);
    if (!ElementSize)
        sys_FatalEngineError(ERR_WRITING_ZERO_BYTES_TO_FILE, 81, 0);
    v3 = fopen(FileName, "ab");
    if (!v3)
        sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 81, 0);
    if (fwrite(Buffer, ElementSize, 1u, v3) != 1)
    {
        fclose(v3);
        sys_FatalEngineError(ERR_WRITE_FAILURE_ON_FILE, 81, 0);
    }
    if (fclose(v3))
        sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 81, 0);
}

//----- (004059B0) --------------------------------------------------------
void TruncateOrTouchFile(char* FileName)
{
    FILE* v1; // eax

    sys_strcpy_to_global_buffer(FileName);
    v1 = fopen(FileName, "wb");
    if (!v1)
        sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 82, 0);
    if (fclose(v1))
        sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 82, 0);
}

//----- (00405A00) --------------------------------------------------------
void File_SetCurrentGlobalReaderFile(char* FileName)
{
    int v1; // eax

    if (g_IsFileOpen)
    {
        v1 = fclose(g_pCurrentFileHandle);
        g_IsFileOpen = 0;
        if (v1)
            sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 22, 0);
    }
    sys_strcpy_to_global_buffer(FileName);
    g_pCurrentFileHandle = fopen(FileName, "rb");
    if (!g_pCurrentFileHandle)
        sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 21, 0);
    g_IsFileOpen = 1;
}

//----- (00405A80) --------------------------------------------------------
void File_Close()
{
    int v0; // eax

    if (g_IsFileOpen)
    {
        v0 = fclose(g_pCurrentFileHandle);
        g_IsFileOpen = 0;
        if (v0)
            sys_FatalEngineError(ERR_UNABLE_TO_CLOSE_FILE, 22, 0);
    }
}

//----- (00405AC0) --------------------------------------------------------
void File_SkipBytes(int Offset)
{
    if (!g_IsFileOpen)
        sys_FatalEngineError(ERR_READ_FROM_UNOPENED_FILE, 25, 0);
    if (fseek(g_pCurrentFileHandle, Offset, 1))
    {
        if (g_IsFileOpen)
        {
            fclose(g_pCurrentFileHandle);
            g_IsFileOpen = 0;
        }
        sys_FatalEngineError(ERR_FSEEK_ERROR, 25, 0);
    }
}

//----- (00405B30) --------------------------------------------------------
void File_Read(void* Buffer, size_t ElementSize)
{
    if (!g_IsFileOpen)
        sys_FatalEngineError(ERR_READ_FROM_UNOPENED_FILE, 23, 0);
    if (fread(Buffer, ElementSize, 1u, g_pCurrentFileHandle) != 1)
    {
        if (g_IsFileOpen)
        {
            fclose(g_pCurrentFileHandle);
            g_IsFileOpen = 0;
        }
        sys_FatalEngineError(ERR_READ_FAILURE, 23, 0);
    }
}

static __inline void File_ScanUntilMatchInline(char* pStr)
{
    int32_t i = 0;
    int32_t ch;

    while (1)
    {
        ch = fgetc(g_pCurrentFileHandle);

        if (ch == EOF)
        {
            sys_FatalEngineError(ERR_CANNOT_FIND_KEY_IN_FILE, 98, pStr);
        }

        if (pStr[i] == ch)
        {
            if (!pStr[++i])
            {
                return;
            }
        }
        else
        {
            i = 0;
        }
    }
}

//----- (00405BA0) --------------------------------------------------------
void File_ScanUntilMatch(char* pStr)
{
    File_ScanUntilMatchInline(pStr);
}

//----- (00405BF0) --------------------------------------------------------
int32_t Mission_ParseIntegerToken(void)
{
    int32_t val = 0;   // Allocated to EBX -> restores 'push ebx' & 'xor ebx, ebx'
    int32_t ch;        // Allocated to ESI -> restores 'mov esi, eax' after fgetc
    int32_t state = 0; // Allocated to EDI -> 'xor edi, edi'

    while (1)
    {
        ch = fgetc(g_pCurrentFileHandle);

        if (ch == ',' || ch == EOF)
        {
            break;
        }

        if (ch == '[')
        {
            // Passing 'ch' here forces MSVC to keep 'ch' in a non-volatile register
            if (ungetc(ch, g_pCurrentFileHandle) != ch)
            {
                sys_FatalEngineError(ERR_UNGETC_FAILURE, 100, 0);
            }
            break;
        }

        switch (state)
        {
        case 0:
            if (ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t')
            {
                break;
            }
            state = 1;
            /* fall through */

        case 1:
            if (ch >= '0' && ch <= '9')
            {
                val = val * 10 + ch - '0';
            }
            else if (ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t')
            {
                state = 2;
            }
            else
            {
                sys_FatalEngineError(ERR_INVALID_INTEGER_ENCOUNTERED, 100, 0);
            }
            break;

        case 2:
            if (ch != ' ' && ch != '\n' && ch != '\r' && ch != '\t')
            {
                sys_FatalEngineError(ERR_INVALID_INTEGER_ENCOUNTERED, 100, 0);
            }
            break;

        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 100, state);
            break;
        }
    }
    return val;
}

//----- (00405D00) --------------------------------------------------------
void File_ReadStringToken(char* outBuffer, int32_t maxBufferSize, char delimiter)
{
    int32_t v3; // esi
    int32_t v4; // ebp
    int32_t v5; // eax
    int32_t v6; // [esp+10h] [ebp-8h]

    v6 = -1;
    v3 = 0;
    v4 = 0;
    while (1)
    {
        v5 = fgetc(g_pCurrentFileHandle);
        if (v5 == delimiter || v5 == -1)
            break;
        if (v4)
        {
            if (v4 != 1)
            {
                sys_FatalEngineError(ERR_INVALID_CASE, 101, v4);
                continue;
            }
            goto LABEL_12;
        }
        if (v5 != 32 && v5 != 10 && v5 != 13 && v5 != 9)
        {
            v4 = 1;
        LABEL_12:
            if (v5 == -1)
                sys_FatalEngineError(ERR_EOF_IN_TEXT_STRING, 101, 0);
            if (v5 != 32 && v5 != 10 && v5 != 13 && v5 != 9)
            {
                v6 = v3;
                if (v3 < maxBufferSize)
                    goto LABEL_21;
                sys_FatalEngineError(ERR_TEXT_STRING_TOO_LONG, 101, 0);
            }
            if (v3 >= maxBufferSize)
                continue;
        LABEL_21:
            outBuffer[v3] = v5;
            ++v3;
        }
    }
    outBuffer[v6 + 1] = 0;
}
