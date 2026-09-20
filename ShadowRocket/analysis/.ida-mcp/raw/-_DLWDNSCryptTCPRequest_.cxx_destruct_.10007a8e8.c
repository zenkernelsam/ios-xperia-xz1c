// -[DLWDNSCryptTCPRequest .cxx_destruct] @ 0x10007a8e8
void __cdecl -[DLWDNSCryptTCPRequest .cxx_destruct](DLWDNSCryptTCPRequest *self, SEL a2)
{
  objc_storeStrong((id *)&self->_nonce, 0);
  objc_storeStrong((id *)&self->_query, 0);
}
