// -[DLWDoqSocket canUpgrade] @ 0x1001cd618 size=0x1c
bool __cdecl -[DLWDoqSocket canUpgrade](DLWDoqSocket *self, SEL a2)
{
  return -[DLWDoqSocket handshakes](self, "handshakes") != 0;
}