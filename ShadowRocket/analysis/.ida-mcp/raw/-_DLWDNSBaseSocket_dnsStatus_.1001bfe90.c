// -[DLWDNSBaseSocket dnsStatus] @ 0x1001bfe90 size=0x68
id __cdecl -[DLWDNSBaseSocket dnsStatus](DLWDNSBaseSocket *self, SEL a2)
{
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("connected => %d tx => %llu rx => %llu"),
           -[DLWDNSBaseSocket connected](self, "connected"),
           -[DLWDNSBaseSocket txPackets](self, "txPackets"),
           -[DLWDNSBaseSocket rxPackets](self, "rxPackets"));
}