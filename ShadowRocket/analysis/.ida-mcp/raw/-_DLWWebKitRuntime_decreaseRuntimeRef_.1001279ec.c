// -[DLWWebKitRuntime decreaseRuntimeRef] @ 0x1001279ec
void __cdecl -[DLWWebKitRuntime decreaseRuntimeRef](DLWWebKitRuntime *self, SEL a2)
{
  -[DLWWebKitRuntime setRefCount:](self, "setRefCount:", (char *)-[DLWWebKitRuntime refCount](self, "refCount") - 1);
  if ( -[DLWWebKitRuntime refCount](self, "refCount") )
  {
    if ( (-[DLWWebKitRuntime refCount](self, "refCount") & 0x8000000000000000LL) == 0 )
      return;
    -[DLWWebKitRuntime setRefCount:](self, "setRefCount:", 0);
  }
  -[DLWWebKitRuntime setBusy:](self, "setBusy:", 0);
  -[DLWWebKitRuntime setLastUsed:](self, "setLastUsed:", CFAbsoluteTimeGetCurrent());
}
