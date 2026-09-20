// -[DLWDNSPlainSocket setRelay:] @ 0x1001c299c size=0x14
void __cdecl -[DLWDNSPlainSocket setRelay:](DLWDNSPlainSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_relay, a3);
}