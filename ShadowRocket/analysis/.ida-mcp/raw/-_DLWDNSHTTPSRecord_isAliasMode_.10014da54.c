// -[DLWDNSHTTPSRecord isAliasMode] @ 0x10014da54
bool __cdecl -[DLWDNSHTTPSRecord isAliasMode](DLWDNSHTTPSRecord *self, SEL a2)
{
  return -[DLWDNSHTTPSRecord priority](self, "priority") == 0;
}
