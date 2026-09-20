// -[DLWDNSCryptSocket connectWithServer:] @ 0x10007a9c8 size=0x1a4
void __cdecl -[DLWDNSCryptSocket connectWithServer:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSCryptSession *v5; // x21
  void *v6; // x22
  void *v7; // x23
  DLWDNSCryptSession *v8; // x21
  DLWDNSCryptSession *v9; // x21
  DLWDNSPlainSocket *v10; // x21
  OS_dispatch_queue *v11; // x22
  DLWDNSPlainSocket *v12; // x21
  DLWDNSPlainSocket *v13; // x20

  v4 = objc_retain(a3);
  -[DLWDNSBaseSocket setDnsServer:](self, "setDnsServer:", v4);
  -[DLWDNSCryptSocket setTcpServer:](self, "setTcpServer:", 0);
  -[DLWDNSCryptSocket setClosed:](self, "setClosed:", 0);
  -[DLWDNSBaseSocket setFailed:](self, "setFailed:", 0);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 1);
  v5 = objc_alloc(&OBJC_CLASS___DLWDNSCryptSession);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "dnsCryptStamp"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "providerPublicKey"));
  v8 = -[DLWDNSCryptSession initWithProviderPublicKey:](v5, "initWithProviderPublicKey:", v7);
  -[DLWDNSCryptSocket setSession:](self, "setSession:", v8);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  objc_release(v9);
  if ( v9 )
  {
    if ( (unsigned int)objc_msgSend(v4, "DNSCryptTCP") )
    {
      -[DLWDNSCryptSocket beginCertificateFetchUsingTCP:](self, "beginCertificateFetchUsingTCP:", 1);
    }
    else
    {
      v10 = objc_alloc(&OBJC_CLASS___DLWDNSPlainSocket);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      v12 = -[DLWDNSBaseSocket initWithDelegate:queue:](v10, "initWithDelegate:queue:", self, v11);
      -[DLWDNSCryptSocket setUdpSocket:](self, "setUdpSocket:", v12);
      objc_release(v12);
      objc_release(v11);
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
      -[DLWDNSPlainSocket connectWithServer:](v13, "connectWithServer:", v4);
      objc_release(v13);
    }
  }
  else
  {
    -[DLWDNSCryptSocket notifyCloseWithReason:](self, "notifyCloseWithReason:", CFSTR("invalid DNSCrypt session"));
  }
  objc_release(v4);
}