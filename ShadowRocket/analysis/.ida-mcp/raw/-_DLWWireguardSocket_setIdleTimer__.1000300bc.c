// -[DLWWireguardSocket setIdleTimer:] @ 0x1000300bc
void __cdecl -[DLWWireguardSocket setIdleTimer:](DLWWireguardSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_idleTimer, a3);
}
