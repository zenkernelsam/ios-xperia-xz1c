// -[NSString isDNSServiceReverseBrowseDomain] @ 0x1000d9578
bool __cdecl -[NSString isDNSServiceReverseBrowseDomain](NSString *self, SEL a2)
{
  if ( -[NSString hasPrefix:](self, "hasPrefix:", CFSTR("b._dns-sd._udp."))
    || -[NSString hasPrefix:](self, "hasPrefix:", CFSTR("db._dns-sd._udp.")) )
  {
    return 1;
  }
  else
  {
    return -[NSString hasPrefix:](self, "hasPrefix:", CFSTR("lb._dns-sd._udp."));
  }
}
