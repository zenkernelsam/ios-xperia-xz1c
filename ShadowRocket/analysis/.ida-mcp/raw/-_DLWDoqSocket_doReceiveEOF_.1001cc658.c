// -[DLWDoqSocket doReceiveEOF] @ 0x1001cc658 size=0xc
void __cdecl -[DLWDoqSocket doReceiveEOF](DLWDoqSocket *self, SEL a2)
{
  -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", CFSTR("receive eof"));
}