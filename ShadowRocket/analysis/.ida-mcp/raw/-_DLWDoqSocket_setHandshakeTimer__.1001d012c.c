// -[DLWDoqSocket setHandshakeTimer:] @ 0x1001d012c size=0x14
void __cdecl -[DLWDoqSocket setHandshakeTimer:](DLWDoqSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_handshakeTimer, a3);
}