// -[DLWHTTP2Backend backendHasFailed] @ 0x1001da150 size=0x1c
bool __cdecl -[DLWHTTP2Backend backendHasFailed](DLWHTTP2Backend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 1) == 0;
}