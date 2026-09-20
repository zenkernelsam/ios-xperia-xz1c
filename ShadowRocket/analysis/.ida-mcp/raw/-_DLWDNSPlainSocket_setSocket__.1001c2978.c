// -[DLWDNSPlainSocket setSocket:] @ 0x1001c2978 size=0x14
void __cdecl -[DLWDNSPlainSocket setSocket:](DLWDNSPlainSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_socket, a3);
}