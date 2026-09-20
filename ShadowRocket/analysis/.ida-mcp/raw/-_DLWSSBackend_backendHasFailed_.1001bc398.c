// -[DLWSSBackend backendHasFailed] @ 0x1001bc398 size=0x1c
bool __cdecl -[DLWSSBackend backendHasFailed](DLWSSBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 0x100) == 0;
}