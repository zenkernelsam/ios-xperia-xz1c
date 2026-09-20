// -[DLWHTTP3Session doReceiveEOFWithSocket:] @ 0x100058c7c size=0xc
void __cdecl -[DLWHTTP3Session doReceiveEOFWithSocket:](DLWHTTP3Session *self, SEL a2, id a3)
{
  -[DLWHTTP3Session reconnectWithReason:](self, "reconnectWithReason:", CFSTR("receive eof"));
}