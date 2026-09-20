// -[DLWWebKitRuntimePool setCleanupTimer:] @ 0x10012b9a0
void __cdecl -[DLWWebKitRuntimePool setCleanupTimer:](DLWWebKitRuntimePool *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_cleanupTimer, a3);
}
