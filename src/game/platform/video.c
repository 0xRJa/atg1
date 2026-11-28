#include "video.h"
#include "audio.h"
#include "mglimpl.h"

char* g_IntroMoviePathStringPtr = "..\\gtadata\\movie.smk";
int g_bWindowPlaybackAborted = 0;

//----- (0040CBE0) --------------------------------------------------------
void Video_PlayIntroMovie()
{
    /* Original Smacker intro. Empty unless ATG_COMP_ALL is set. */
#ifdef ATG_COMP_ALL
    SmackContext* v0; // esi
    uint32_t v1; // edi
    int NextKeyPress; // eax

    Input_ClearAll();
    if (Audio_InitializeDigitalDriver())
        SmackSoundUseMSS(g_DigitalDriverHandle);
    v0 = (SmackContext*)SmackOpen(g_IntroMoviePathStringPtr, 1040384, -1);
    if (v0)
    {
        Engine_SwitchContext(-1);
        if (g_bWindowPlaybackAborted)
        {
            SmackClose(v0);
            Video_ShutdownAIL();
        }
        else
        {
            v1 = 0;
            SmackToBuffer(
                v0,
                0,
                20,
                g_SecondaryStagingSurface->strideBytes,
                g_SecondaryStagingSurface->canvasHeight,
                g_SecondaryStagingSurface->pPixelBuffer,
                0);
            if (v0->totalFrames)
            {
                do
                {
                    if (v0->isPaletteChanged)
                        Gfx_SetSmackerHardwarePalette((ColorRGB24*)v0->paletteRGB);
                    SmackDoFrame(v0);
                    while (SmackToBufferRect(v0, 0))
                        Mgl_StretchBlitSurface(
                            g_PrimarySurfaceContext,
                            g_SecondaryStagingSurface,
                            v0->dirtyRectX,
                            v0->dirtyRectY,
                            v0->dirtyRectX + v0->dirtyRectWidth,
                            v0->dirtyRectY + v0->dirtyRectHeight,
                            2 * v0->dirtyRectX,
                            2 * v0->dirtyRectY,
                            2 * (v0->dirtyRectX + v0->dirtyRectWidth),
                            2 * (v0->dirtyRectY + v0->dirtyRectHeight));
                    if (v0->totalFrames > v1)
                        SmackNextFrame(v0);
                    while (SmackWait(v0))
                        ;
                    NextKeyPress = Input_GetNextKeyPress();
                    if (NextKeyPress && NextKeyPress != 56)
                        break;
                    ++v1;
                } while (v0->totalFrames > v1);
            }
            memset(v0->paletteRGB, 0, sizeof(v0->paletteRGB));
            Mgl_ClearDeviceContext();
            MGL_bitBlt(g_PrimarySurfaceContext, g_SecondaryStagingSurface, 0, 0, 640, 480, 0, 0, 0);
            Gfx_SetSmackerHardwarePalette((ColorRGB24*)v0->paletteRGB);
            SmackClose(v0);
            Video_ShutdownAIL();
        }
    }
    else
    {
        Video_ShutdownAIL();
    }
#endif
}
// 787628: using guessed type int __stdcall SmackClose(_DWORD);
// 78762C: using guessed type int __stdcall SmackWait(_DWORD);
// 787630: using guessed type int __stdcall SmackNextFrame(_DWORD);
// 787634: using guessed type int __stdcall SmackToBufferRect(_DWORD, _DWORD);
// 787638: using guessed type int __stdcall SmackDoFrame(_DWORD);
// 78763C: using guessed type int __stdcall SmackToBuffer(_DWORD, _DWORD, _DWORD, _DWORD, _DWORD, _DWORD, _DWORD);
// 787640: using guessed type int __stdcall SmackSoundUseMSS(_DWORD);
// 787644: using guessed type int __stdcall SmackOpen(_DWORD, _DWORD, _DWORD);