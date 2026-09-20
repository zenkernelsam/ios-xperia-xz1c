// -[DLWDNSPlainSocket .cxx_destruct] @ 0x1001c29b0 size=0x40
void __cdecl -[DLWDNSPlainSocket .cxx_destruct](DLWDNSPlainSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_relay, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}