// -[DLWDoqSocket reconnect] @ 0x1001cc664 size=0x24
void __cdecl -[DLWDoqSocket reconnect](DLWDoqSocket *self, SEL a2)
{
  -[DLWDoqSocket cleanup](self, "cleanup");
  -[DLWDoqSocket connect](self, "connect");
}