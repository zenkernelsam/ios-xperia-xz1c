// -[DLWDNSIPv6Probe cancel] @ 0x10018bf8c
void __cdecl -[DLWDNSIPv6Probe cancel](DLWDNSIPv6Probe *self, SEL a2)
{
  NSMutableArray *v3; // x20

  -[DLWDNSIPv6Probe setGeneration:](
    self,
    "setGeneration:",
    (char *)-[DLWDNSIPv6Probe generation](self, "generation") + 1);
  -[DLWDNSIPv6Probe setInFlightKey:](self, "setInFlightKey:", 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe completions](self, "completions"));
  -[NSMutableArray removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  -[DLWDNSIPv6Probe cancelActiveQuery](self, "cancelActiveQuery");
}
