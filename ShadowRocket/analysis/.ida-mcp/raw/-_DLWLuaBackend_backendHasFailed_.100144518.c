// -[DLWLuaBackend backendHasFailed] @ 0x100144518 size=0x1c
bool __cdecl -[DLWLuaBackend backendHasFailed](DLWLuaBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 1) == 0;
}