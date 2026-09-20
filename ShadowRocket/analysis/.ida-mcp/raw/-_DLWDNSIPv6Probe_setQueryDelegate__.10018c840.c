// -[DLWDNSIPv6Probe setQueryDelegate:] @ 0x10018c840
void __cdecl -[DLWDNSIPv6Probe setQueryDelegate:](DLWDNSIPv6Probe *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_queryDelegate, a3);
}
