// -[DLWDNSCryptSocket finishCurrentTCPRequestWithFailure:] @ 0x10007dd10 size=0xe4
void __cdecl -[DLWDNSCryptSocket finishCurrentTCPRequestWithFailure:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSCryptTCPRequest *v5; // x21
  DLWDotSocket *v6; // x22
  void *v7; // x23

  v4 = objc_retain(a3);
  -[DLWDNSCryptSocket cancelTCPTimeout](self, "cancelTCPTimeout");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
  -[DLWDNSCryptSocket setCurrentTCPRequest:](self, "setCurrentTCPRequest:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
  -[DLWDNSCryptSocket setTcpSocket:](self, "setTcpSocket:", 0);
  -[DLWDotSocket close](v6, "close");
  if ( !-[DLWDNSCryptTCPRequest type](v5, "type") )
  {
    v7 = -[DLWDNSCryptTCPRequest certificateGeneration](v5, "certificateGeneration");
    if ( v7 == (void *)-[DLWDNSCryptSocket certificateGeneration](self, "certificateGeneration") )
    {
      if ( -[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate") )
        -[DLWDNSCryptSocket certificateFetchFailed:](self, "certificateFetchFailed:", v4);
    }
  }
  -[DLWDNSCryptSocket startNextTCPRequest](self, "startNextTCPRequest");
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
}