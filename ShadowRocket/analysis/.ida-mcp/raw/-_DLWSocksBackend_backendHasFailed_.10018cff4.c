// -[DLWSocksBackend backendHasFailed] @ 0x10018cff4 size=0x1c
bool __cdecl -[DLWSocksBackend backendHasFailed](DLWSocksBackend *self, SEL a2)
{
  return (-[DLWBackend flags](self, "flags") & 4) == 0;
}