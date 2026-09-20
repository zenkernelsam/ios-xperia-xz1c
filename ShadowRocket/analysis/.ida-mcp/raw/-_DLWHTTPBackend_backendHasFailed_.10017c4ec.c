// -[DLWHTTPBackend backendHasFailed] @ 0x10017c4ec size=0x1c
bool __cdecl -[DLWHTTPBackend backendHasFailed](DLWHTTPBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 1) == 0;
}