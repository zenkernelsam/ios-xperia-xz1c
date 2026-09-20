// -[DLWDNSCryptSocket cancelTCPTimeout] @ 0x10007b254 size=0x30
void __cdecl -[DLWDNSCryptSocket cancelTCPTimeout](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDispatchTimer *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpTimeoutTimer](self, "tcpTimeoutTimer"));
  -[DLWDispatchTimer startAtForever](v2, "startAtForever");
  objc_release(v2);
}