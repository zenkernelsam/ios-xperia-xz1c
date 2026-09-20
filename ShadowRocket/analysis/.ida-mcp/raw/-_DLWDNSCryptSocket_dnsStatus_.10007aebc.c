// -[DLWDNSCryptSocket dnsStatus] @ 0x10007aebc size=0xd4
id __cdecl -[DLWDNSCryptSocket dnsStatus](DLWDNSCryptSocket *self, SEL a2)
{
  _BOOL8 v3; // x21
  DLWDNSCryptSession *v4; // x22
  void *v5; // x23
  DLWDNSCryptSession *v6; // x24
  NSString *v7; // x19

  v3 = -[DLWDNSBaseSocket connected](self, "connected");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  v5 = (void *)-[DLWDNSCryptSession certificateSerial](v4, "certificateSerial");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("connected => %d cert => %u/%u tx => %llu rx => %llu"),
           v3,
           v5,
           -[DLWDNSCryptSession certificateNotAfter](v6, "certificateNotAfter"),
           -[DLWDNSBaseSocket txPackets](self, "txPackets"),
           -[DLWDNSBaseSocket rxPackets](self, "rxPackets")));
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}