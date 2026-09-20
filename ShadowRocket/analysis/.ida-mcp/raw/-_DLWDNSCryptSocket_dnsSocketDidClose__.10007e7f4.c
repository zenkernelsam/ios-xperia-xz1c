// -[DLWDNSCryptSocket dnsSocketDidClose:] @ 0x10007e7f4 size=0xb8
void __cdecl -[DLWDNSCryptSocket dnsSocketDidClose:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDotSocket *v5; // x21
  DLWDNSPlainSocket *v6; // x0
  DLWDNSPlainSocket *v7; // x21
  unsigned __int8 v8; // w22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
  objc_release(v5);
  if ( v5 == v4 )
  {
    -[DLWDNSCryptSocket finishCurrentTCPRequestWithFailure:](
      self,
      "finishCurrentTCPRequestWithFailure:",
      CFSTR("TCP connection closed"));
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
    v7 = v6;
    if ( v6 == v4 )
    {
      v8 = -[DLWDNSCryptSocket closed](self, "closed");
      objc_release(v7);
      if ( (v8 & 1) == 0 )
        -[DLWDNSCryptSocket notifyCloseWithReason:](self, "notifyCloseWithReason:", CFSTR("UDP transport closed"));
    }
    else
    {
      objc_release(v6);
    }
  }
  objc_release(v4);
}