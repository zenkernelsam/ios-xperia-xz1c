// -[DLWMasqueSocket .cxx_destruct] @ 0x100032338
void __cdecl -[DLWMasqueSocket .cxx_destruct](DLWMasqueSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_connectHost, 0);
  objc_storeStrong((id *)&self->_tickTimer, 0);
  objc_storeStrong((id *)&self->_relaySocket, 0);
}
