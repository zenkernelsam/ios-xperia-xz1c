// -[DLWDNSCryptSocket closeTransports] @ 0x10007b778 size=0xbc
void __cdecl -[DLWDNSCryptSocket closeTransports](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDNSPlainSocket *v3; // x20
  DLWDNSPlainSocket *v4; // x20
  DLWDotSocket *v5; // x20
  DLWDotSocket *v6; // x20

  -[DLWDNSCryptSocket cancelTCPTimeout](self, "cancelTCPTimeout");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
  -[DLWDNSBaseSocket setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
  -[DLWDNSPlainSocket close](v4, "close");
  objc_release(v4);
  -[DLWDNSCryptSocket setUdpSocket:](self, "setUdpSocket:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
  -[DLWDNSBaseSocket setDelegate:](v5, "setDelegate:", 0);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
  -[DLWDotSocket close](v6, "close");
  objc_release(v6);
  -[DLWDNSCryptSocket setTcpSocket:](self, "setTcpSocket:", 0);
}