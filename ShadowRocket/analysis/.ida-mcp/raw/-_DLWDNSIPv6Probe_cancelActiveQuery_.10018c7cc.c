// -[DLWDNSIPv6Probe cancelActiveQuery] @ 0x10018c7cc
void __cdecl -[DLWDNSIPv6Probe cancelActiveQuery](DLWDNSIPv6Probe *self, SEL a2)
{
  DLWDNSQuery *v3; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe activeQuery](self, "activeQuery"));
  -[DLWDNSIPv6Probe setActiveQuery:](self, "setActiveQuery:", 0);
  if ( v3 )
    -[DLWDNSQuery cancel](v3, "cancel");
  objc_release(v3);
}
