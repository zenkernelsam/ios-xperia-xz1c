// -[DLWXHTTP3Socket doReceiveEOFWithSocket:] @ 0x1001c91dc
void __cdecl -[DLWXHTTP3Socket doReceiveEOFWithSocket:](DLWXHTTP3Socket *self, SEL a2, id a3)
{
  -[DLWXHTTP3Socket reconnectWithReason:](self, "reconnectWithReason:", CFSTR("receive eof"));
}
