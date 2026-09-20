// -[DLWDNSHTTPSRecord .cxx_destruct] @ 0x10014de44
void __cdecl -[DLWDNSHTTPSRecord .cxx_destruct](DLWDNSHTTPSRecord *self, SEL a2)
{
  objc_storeStrong((id *)&self->_ech, 0);
  objc_storeStrong((id *)&self->_ipv6Hints, 0);
  objc_storeStrong((id *)&self->_ipv4Hints, 0);
  objc_storeStrong((id *)&self->_alpn, 0);
  objc_storeStrong((id *)&self->_targetName, 0);
}
