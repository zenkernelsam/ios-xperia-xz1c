// -[DLWFallbackTestContext .cxx_destruct] @ 0x1001639d4
void __cdecl -[DLWFallbackTestContext .cxx_destruct](DLWFallbackTestContext *self, SEL a2)
{
  objc_storeStrong((id *)&self->_itemsByServerId, 0);
  objc_storeStrong((id *)&self->_mutableServers, 0);
}
