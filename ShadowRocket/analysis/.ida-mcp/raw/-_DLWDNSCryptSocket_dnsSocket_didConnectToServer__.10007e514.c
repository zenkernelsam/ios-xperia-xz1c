// -[DLWDNSCryptSocket dnsSocket:didConnectToServer:] @ 0x10007e514 size=0xfc
void __cdecl -[DLWDNSCryptSocket dnsSocket:didConnectToServer:](DLWDNSCryptSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWDotSocket *v6; // x21
  DLWDNSCryptTCPRequest *v7; // x22
  unsigned int v8; // w23
  DLWDNSPlainSocket *v9; // x21

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
  if ( v6 != v5 )
    goto LABEL_6;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
  if ( (void *)-[DLWDNSCryptTCPRequest type](v7, "type") != (void *)1 )
  {
    objc_release(v7);
LABEL_6:
    objc_release(v6);
    goto LABEL_7;
  }
  v8 = -[DLWDNSCryptSocket hasUsableCertificate](self, "hasUsableCertificate");
  objc_release(v7);
  objc_release(v6);
  if ( v8 )
    goto LABEL_9;
LABEL_7:
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
  objc_release(v9);
  if ( v9 == v5 )
  {
    if ( -[DLWDNSCryptSocket hasUsableCertificate](self, "hasUsableCertificate") )
    {
LABEL_9:
      -[DLWDNSCryptSocket notifyConnectedIfNeeded](self, "notifyConnectedIfNeeded");
      goto LABEL_12;
    }
    if ( !-[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate") )
      -[DLWDNSCryptSocket beginCertificateFetchUsingTCP:](self, "beginCertificateFetchUsingTCP:", 0);
  }
LABEL_12:
  objc_release(v5);
}