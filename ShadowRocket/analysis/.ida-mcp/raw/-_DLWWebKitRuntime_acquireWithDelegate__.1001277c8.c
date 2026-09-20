// -[DLWWebKitRuntime acquireWithDelegate:] @ 0x1001277c8
void __cdecl -[DLWWebKitRuntime acquireWithDelegate:](DLWWebKitRuntime *self, SEL a2, id a3)
{
  -[DLWWebKitRuntime setDelegate:](self, "setDelegate:", a3);
  -[DLWWebKitRuntime increaseRuntimeRef](self, "increaseRuntimeRef");
}
