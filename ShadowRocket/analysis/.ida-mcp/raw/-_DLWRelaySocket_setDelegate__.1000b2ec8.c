// -[DLWRelaySocket setDelegate:] @ 0x1000b2ec8
void __cdecl -[DLWRelaySocket setDelegate:](DLWRelaySocket *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
