// -[DLWWireguardSocket setHandshakeTimer:] @ 0x1000300e0
void __cdecl -[DLWWireguardSocket setHandshakeTimer:](DLWWireguardSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_handshakeTimer, a3);
}
