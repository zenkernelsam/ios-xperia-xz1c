// -[DLWGFWPressBackend backendHasFailed] @ 0x1001abba0 size=0x18
bool __cdecl -[DLWGFWPressBackend backendHasFailed](DLWGFWPressBackend *self, SEL a2)
{
  return !-[DLWGFWPressBackend reading](self, "reading");
}