// -[DLWDNSCryptSocket invalidateTCPTimeoutTimer] @ 0x10007b284 size=0x40
void __cdecl -[DLWDNSCryptSocket invalidateTCPTimeoutTimer](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpTimeoutTimer](self, "tcpTimeoutTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWDNSCryptSocket setTcpTimeoutTimer:](self, "setTcpTimeoutTimer:", 0);
}