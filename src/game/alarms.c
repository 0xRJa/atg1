#include "alarms.h"
#include "system.h"
#include "game.h"
#include "triggers.h"
#include "script.h"
#include <string.h>

AlarmNode* g_AlarmFreeListHead;
AlarmNode g_AlarmListSentinel;
AlarmNode g_AlarmNodePool[10];
AlarmNode* g_AlarmListHead;

//----- (00472640) --------------------------------------------------------
void Alarm_InitializeSubsystem(void)
{
    int i;

    g_AlarmListHead = &g_AlarmListSentinel;
    g_EngineTickCounter = 0;
    g_AlarmListHead->trigerTime = -1;
    g_AlarmListHead->pNext = NULL;
    g_AlarmListHead->pPrev = NULL;

    g_AlarmFreeListHead = g_AlarmNodePool;
    for (i = 0; i < 9; i++)
        g_AlarmNodePool[i].pNext = &g_AlarmNodePool[i + 1];
    g_AlarmNodePool[9].pNext = NULL;
}

//----- (004726A0) --------------------------------------------------------
void Alarm_Register(int32_t tickDelay, int32_t alarmType, int32_t userData)
{
    AlarmEvent event;
    AlarmNode* pInsertBefore;
    uint32_t triggerTick;
    AlarmNode* pNewAlarm;
    AlarmNode** ppNext;
    AlarmNode* pPrevious;

    event.alarmType = alarmType;
    event.userData = userData;
    pInsertBefore = g_AlarmListHead;
    for (triggerTick = (uint32_t)g_EngineTickCounter + tickDelay;
         (uint32_t)pInsertBefore->trigerTime < triggerTick;
         pInsertBefore = pInsertBefore->pNext)
        ;
    if (!g_AlarmFreeListHead)
        sys_FatalEngineError(ERR_ALARM_LIST_OVERFLOW, 80, 0);
    pNewAlarm = g_AlarmFreeListHead;
    ppNext = &g_AlarmFreeListHead->pNext;
    g_AlarmFreeListHead = g_AlarmFreeListHead->pNext;
    pNewAlarm->trigerTime = triggerTick;
    memcpy(&pNewAlarm->event, &event, sizeof(event));
    *ppNext = pInsertBefore;
    pPrevious = pInsertBefore->pPrev;
    pInsertBefore->pPrev = pNewAlarm;
    pNewAlarm->pPrev = pPrevious;
    if (!pPrevious)
        g_AlarmListHead = pNewAlarm;
    else
        pPrevious->pNext = pNewAlarm;
}

//----- (00472740) --------------------------------------------------------
void Alarm_ScheduleEvent(int32_t tickDelay, int32_t eventUserData)
{
    AlarmNode* pExistingAlarm;
    AlarmNode* pExistingPrevious;
    AlarmNode** ppExistingNext;
    AlarmNode* pReplacementPosition;
    uint32_t replacementTick;
    AlarmNode* pReplacementAlarm;
    AlarmNode** ppReplacementNext;
    AlarmNode* pReplacementPrevious;
    uint32_t triggerTick;
    AlarmNode* pInsertBefore;
    AlarmNode* pNewAlarm;
    AlarmNode** ppNewNext;
    AlarmNode* pNewPrevious;

    pExistingAlarm = g_AlarmListHead;
    if (!g_AlarmListHead)
        goto scheduleNewEvent;
    do
    {
        if (pExistingAlarm->event.alarmType == 1)
            break;
        pExistingAlarm = pExistingAlarm->pNext;
    } while (pExistingAlarm);
    if (pExistingAlarm)
    {
        if (pExistingAlarm->event.userData < 0 && eventUserData > 0)
        {
            pExistingPrevious = pExistingAlarm->pPrev;
            ppExistingNext = &pExistingAlarm->pNext;
            if (pExistingPrevious)
                pExistingPrevious->pNext = *ppExistingNext;
            else
                g_AlarmListHead = *ppExistingNext;
            if (*ppExistingNext)
                (*ppExistingNext)->pPrev = pExistingAlarm->pPrev;
            *ppExistingNext = g_AlarmFreeListHead;
            pReplacementPosition = g_AlarmListHead;
            g_AlarmFreeListHead = pExistingAlarm;
            {
                AlarmEvent event = {1, eventUserData};
                for (replacementTick = (uint32_t)g_EngineTickCounter + tickDelay;
                     (uint32_t)pReplacementPosition->trigerTime < replacementTick;
                     pReplacementPosition = pReplacementPosition->pNext)
                    ;
                if (!pExistingAlarm)
                    sys_FatalEngineError(ERR_ALARM_LIST_OVERFLOW, 80, 0);
                pReplacementAlarm = g_AlarmFreeListHead;
                ppReplacementNext = &g_AlarmFreeListHead->pNext;
                g_AlarmFreeListHead = g_AlarmFreeListHead->pNext;
                pReplacementAlarm->trigerTime = replacementTick;
                memcpy(&pReplacementAlarm->event, &event, sizeof(event));
                *ppReplacementNext = pReplacementPosition;
                pReplacementPrevious = pReplacementPosition->pPrev;
                pReplacementPosition->pPrev = pReplacementAlarm;
                pReplacementAlarm->pPrev = pReplacementPrevious;
                if (!pReplacementPrevious)
                    g_AlarmListHead = pReplacementAlarm;
                else
                    pReplacementPrevious->pNext = pReplacementAlarm;
            }
        }
    }
    else
    {
    scheduleNewEvent:
        {
            AlarmEvent event = {1, eventUserData};
            triggerTick = (uint32_t)g_EngineTickCounter + tickDelay;
            for (pInsertBefore = g_AlarmListHead;
                 (uint32_t)pInsertBefore->trigerTime < triggerTick;
                 pInsertBefore = pInsertBefore->pNext)
                ;
            if (!g_AlarmFreeListHead)
                sys_FatalEngineError(ERR_ALARM_LIST_OVERFLOW, 80, 0);
            pNewAlarm = g_AlarmFreeListHead;
            ppNewNext = &g_AlarmFreeListHead->pNext;
            g_AlarmFreeListHead = g_AlarmFreeListHead->pNext;
            pNewAlarm->trigerTime = triggerTick;
            memcpy(&pNewAlarm->event, &event, sizeof(event));
            *ppNewNext = pInsertBefore;
            pNewPrevious = pInsertBefore->pPrev;
            pInsertBefore->pPrev = pNewAlarm;
            pNewAlarm->pPrev = pNewPrevious;
            if (!pNewPrevious)
                g_AlarmListHead = pNewAlarm;
            else
                pNewPrevious->pNext = pNewAlarm;
        }
    }
}

//----- (004728D0) --------------------------------------------------------
void Engine_RouteCallback(uint32_t eventType, int command)
{
    switch (eventType)
    {
    case 0u:
        ScriptSystem_ExecuteDeferredTrigger(command);
        break;
    case 1u:
        Game_SetLevelExit(command);
        break;
    case 2u:
        Barrier_DeactivateAndPlayCloseSFX(command);
        break;
    case 3u:
        Barrier_ActivateAndPlayOpenSFX(command);
        break;
    case 4u:
        ScriptTrigger_SetTriggerStateZero(command);
        break;
    case 5u:
        return;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 79, eventType);
    }
}

//----- (00472950) --------------------------------------------------------
void Alarm_DispatchActiveFrameAlarms()
{
    /* MSVC 4.2 reproduces the retail registers with this declaration order. */
    AlarmEvent* pEvent;
    AlarmNode** ppNext;
    int32_t userData;
    AlarmNode* pAlarm;

    while (g_AlarmListHead->trigerTime == g_EngineTickCounter)
    {
        pAlarm = g_AlarmListHead;
        pEvent = &g_AlarmListHead->event;
        ppNext = &g_AlarmListHead->pNext;
        g_AlarmListHead = g_AlarmListHead->pNext;
        g_AlarmListHead->pPrev = 0;
        *ppNext = g_AlarmFreeListHead;
        g_AlarmFreeListHead = pAlarm;
        userData = pEvent->userData;
        switch (pEvent->alarmType)
        {
        case 0:
            ScriptSystem_ExecuteDeferredTrigger(userData);
            break;
        case 1:
            Game_SetLevelExit(userData);
            break;
        case 2:
            Barrier_DeactivateAndPlayCloseSFX(userData);
            break;
        case 3:
            Barrier_ActivateAndPlayOpenSFX(userData);
            break;
        case 4:
            ScriptTrigger_SetTriggerStateZero(userData);
            break;
        case 5:
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 79, pEvent->alarmType);
        }
    }
    ++g_EngineTickCounter;
}
