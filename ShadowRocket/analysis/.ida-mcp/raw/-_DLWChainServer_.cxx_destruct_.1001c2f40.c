// -[DLWChainServer .cxx_destruct] @ 0x1001c2f40
void __cdecl -[DLWChainServer .cxx_destruct](DLWChainServer *self, SEL a2)
{
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong(&self->_auth, 0);
}
