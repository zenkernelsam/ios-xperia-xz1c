// -[DLWKcpSession doReceiveEOF] @ 0x10016ceb0 size=0xc
void __cdecl -[DLWKcpSession doReceiveEOF](DLWKcpSession *self, SEL a2)
{
  -[DLWKcpSession closeWithReason:](self, "closeWithReason:", CFSTR("kcp receive eof"));
}