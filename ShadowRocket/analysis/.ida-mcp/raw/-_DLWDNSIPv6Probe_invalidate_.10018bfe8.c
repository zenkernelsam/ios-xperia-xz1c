// -[DLWDNSIPv6Probe invalidate] @ 0x10018bfe8
void __cdecl -[DLWDNSIPv6Probe invalidate](DLWDNSIPv6Probe *self, SEL a2)
{
  -[DLWDNSIPv6Probe cancel](self, "cancel");
  -[DLWDNSIPv6Probe setCacheValid:](self, "setCacheValid:", 0);
  -[DLWDNSIPv6Probe setCacheKey:](self, "setCacheKey:", 0);
}
