// -[DLWWebKitRuntimePool scheduleCleanupTimer] @ 0x100128470
void __cdecl -[DLWWebKitRuntimePool scheduleCleanupTimer](DLWWebKitRuntimePool *self, SEL a2)
{
  -[DLWWebKitRuntimePool idleTimeout](self, "idleTimeout");
  -[DLWWebKitRuntimePool scheduleCleanupTimerWithDelay:](self, "scheduleCleanupTimerWithDelay:");
}
