// -[DLWDoqSocket relaySocketDidClose:] @ 0x1001cffe0 size=0xc
void __cdecl -[DLWDoqSocket relaySocketDidClose:](DLWDoqSocket *self, SEL a2, id a3)
{
  -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", CFSTR("relay receive eof"));
}