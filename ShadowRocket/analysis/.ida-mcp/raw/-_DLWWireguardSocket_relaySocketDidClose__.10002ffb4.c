// -[DLWWireguardSocket relaySocketDidClose:] @ 0x10002ffb4
void __cdecl -[DLWWireguardSocket relaySocketDidClose:](DLWWireguardSocket *self, SEL a2, id a3)
{
  -[DLWWireguardSocket closeWithReason:](self, "closeWithReason:", CFSTR("receive eof"));
}
