// -[DLWDNSQuery .cxx_destruct] @ 0x1000a5210
void __cdecl -[DLWDNSQuery .cxx_destruct](DLWDNSQuery *self, SEL a2)
{
  objc_storeStrong((id *)&self->_callbacks, 0);
  objc_storeStrong((id *)&self->_socketIds, 0);
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_cacheKey, 0);
  objc_storeStrong((id *)&self->_payload, 0);
  objc_storeStrong((id *)&self->_header, 0);
  objc_storeStrong((id *)&self->_dnsResult, 0);
  objc_storeStrong((id *)&self->_aaaaData, 0);
  objc_storeStrong((id *)&self->_aData, 0);
  objc_storeStrong((id *)&self->_httpsData, 0);
}
