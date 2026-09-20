// -[DLWWSBackend backendHasFailed] @ 0x1000abbbc size=0x18
bool __cdecl -[DLWWSBackend backendHasFailed](DLWWSBackend *self, SEL a2)
{
  return !-[DLWWSBackend headerReceived](self, "headerReceived");
}