// -[DLWVmessBackend backendHasFailed] @ 0x1000d01cc size=0x1c
bool __cdecl -[DLWVmessBackend backendHasFailed](DLWVmessBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 1) == 0;
}