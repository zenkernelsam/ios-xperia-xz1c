// -[DLWAnyTLSBackend backendHasFailed] @ 0x1001a3ba0 size=0x1c
bool __cdecl -[DLWAnyTLSBackend backendHasFailed](DLWAnyTLSBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 1) == 0;
}