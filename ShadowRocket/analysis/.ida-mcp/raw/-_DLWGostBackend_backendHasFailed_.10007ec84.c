// -[DLWGostBackend backendHasFailed] @ 0x10007ec84 size=0x1c
bool __cdecl -[DLWGostBackend backendHasFailed](DLWGostBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 8) == 0;
}