// -[DLWXUDPPacketParser setBackend:] @ 0x1000ce32c
void __cdecl -[DLWXUDPPacketParser setBackend:](DLWXUDPPacketParser *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_backend, a3);
}
