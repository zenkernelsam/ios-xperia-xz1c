// -[DLWTestStream shouldIgnoreAsyncCallback] @ 0x10005398c
bool __cdecl -[DLWTestStream shouldIgnoreAsyncCallback](DLWTestStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") & 0x180) != 0;
}
