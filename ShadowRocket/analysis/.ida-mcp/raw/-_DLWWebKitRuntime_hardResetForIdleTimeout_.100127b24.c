// -[DLWWebKitRuntime hardResetForIdleTimeout] @ 0x100127b24
void __cdecl -[DLWWebKitRuntime hardResetForIdleTimeout](DLWWebKitRuntime *self, SEL a2)
{
  -[DLWWebKitRuntime setIdleReset:](self, "setIdleReset:", 1);
  -[DLWWebKitRuntime hardReset](self, "hardReset");
}
