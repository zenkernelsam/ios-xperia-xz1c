// -[DLWDNSBaseSocket setDnsServer:] @ 0x1001c0104 size=0xc
void __cdecl -[DLWDNSBaseSocket setDnsServer:](DLWDNSBaseSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_dnsServer, a3);
}