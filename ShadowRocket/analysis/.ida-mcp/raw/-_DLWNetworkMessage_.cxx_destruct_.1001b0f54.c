// -[DLWNetworkMessage .cxx_destruct] @ 0x1001b0f54
void __cdecl -[DLWNetworkMessage .cxx_destruct](DLWNetworkMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_primaryInterface, 0);
  objc_storeStrong((id *)&self->_address, 0);
  objc_storeStrong((id *)&self->_dns, 0);
  objc_storeStrong((id *)&self->_wifi, 0);
}
