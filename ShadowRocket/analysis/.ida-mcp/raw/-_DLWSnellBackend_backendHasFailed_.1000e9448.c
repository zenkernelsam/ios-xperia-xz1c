// -[DLWSnellBackend backendHasFailed] @ 0x1000e9448 size=0x1c
bool __cdecl -[DLWSnellBackend backendHasFailed](DLWSnellBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 0x40) == 0;
}