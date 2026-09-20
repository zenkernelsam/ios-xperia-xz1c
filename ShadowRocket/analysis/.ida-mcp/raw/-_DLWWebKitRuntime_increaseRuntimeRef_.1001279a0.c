// -[DLWWebKitRuntime increaseRuntimeRef] @ 0x1001279a0
void __cdecl -[DLWWebKitRuntime increaseRuntimeRef](DLWWebKitRuntime *self, SEL a2)
{
  -[DLWWebKitRuntime setRefCount:](self, "setRefCount:", (char *)-[DLWWebKitRuntime refCount](self, "refCount") + 1);
  -[DLWWebKitRuntime setBusy:](self, "setBusy:", 1);
  -[DLWWebKitRuntime setIdleReset:](self, "setIdleReset:", 0);
  -[DLWWebKitRuntime setLastUsed:](self, "setLastUsed:", CFAbsoluteTimeGetCurrent());
}
