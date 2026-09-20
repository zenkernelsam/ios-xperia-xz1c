// -[DLWScriptScheduler addIntervalTask:delay:args:] @ 0x1001c4518
// local variable allocation has failed, the output may be wrong!
unsigned __int64 __cdecl -[DLWScriptScheduler addIntervalTask:delay:args:](
        DLWScriptScheduler *self,
        SEL a2,
        id a3,
        int a4,
        id a5)
{
  return -[DLWScriptScheduler addTask:delay:repeat:args:](self, "addTask:delay:repeat:args:", a3, *(_QWORD *)&a4, 1, a5);
}
