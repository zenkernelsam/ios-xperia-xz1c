// -[DLWXUDPPacketParser .cxx_destruct] @ 0x1000ce338
void __cdecl -[DLWXUDPPacketParser .cxx_destruct](DLWXUDPPacketParser *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_backend);
  objc_storeStrong((id *)&self->packets, 0);
}
