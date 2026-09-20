// -[DLWMDNSSocket .cxx_destruct] @ 0x1001c16ec
void __cdecl -[DLWMDNSSocket .cxx_destruct](DLWMDNSSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queryInfos, 0);
}
