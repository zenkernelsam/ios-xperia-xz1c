// -[DLWDNSIPv6Probe queryDelegate] @ 0x10018c828
DLWDNSQueryDelegate *__cdecl -[DLWDNSIPv6Probe queryDelegate](DLWDNSIPv6Probe *self, SEL a2)
{
  return (DLWDNSQueryDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_queryDelegate));
}
