// -[DLWBrookBackend backendHasFailed] @ 0x1001ab374 size=0x1c
bool __cdecl -[DLWBrookBackend backendHasFailed](DLWBrookBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 0x20) == 0;
}