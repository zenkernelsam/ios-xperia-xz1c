// -[DLWRelaySocket setConnectedAddress:] @ 0x1000b2e08
void __cdecl -[DLWRelaySocket setConnectedAddress:](DLWRelaySocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_connectedAddress, a3);
}
