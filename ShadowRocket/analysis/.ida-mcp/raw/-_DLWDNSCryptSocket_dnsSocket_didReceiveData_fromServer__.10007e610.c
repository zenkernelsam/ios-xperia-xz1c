// -[DLWDNSCryptSocket dnsSocket:didReceiveData:fromServer:] @ 0x10007e610 size=0x1e4
void __cdecl -[DLWDNSCryptSocket dnsSocket:didReceiveData:fromServer:](
        DLWDNSCryptSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v7; // x19
  id v8; // x20
  DLWDNSPlainSocket *v9; // x22
  DLWDotSocket *v10; // x22
  DLWDNSCryptTCPRequest *v11; // x23
  DLWDotSocket *v12; // x0
  DLWDotSocket *v13; // x23
  DLWDNSCryptTCPRequest *v14; // x24

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
  objc_release(v9);
  if ( v9 == v7 )
  {
    if ( (unsigned __int64)objc_msgSend(v8, "length") >= 8
      && *(_QWORD *)objc_msgSend(objc_retainAutorelease(v8), "bytes") == 0x386A57766E663672LL )
    {
      -[DLWDNSCryptSocket handleEncryptedResponse:fromTCP:](self, "handleEncryptedResponse:fromTCP:", v8, 0);
    }
    else
    {
      -[DLWDNSCryptSocket handleCertificateResponse:fromTCP:](self, "handleCertificateResponse:fromTCP:", v8, 0);
    }
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
    if ( v10 == v7 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
      objc_release(v11);
      objc_release(v10);
      if ( !v11 )
        goto LABEL_11;
      -[DLWDNSCryptSocket cancelTCPTimeout](self, "cancelTCPTimeout");
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
      if ( -[DLWDotSocket type](v10, "type") )
        -[DLWDNSCryptSocket handleEncryptedResponse:fromTCP:](self, "handleEncryptedResponse:fromTCP:", v8, 1);
      else
        -[DLWDNSCryptSocket handleCertificateResponse:fromTCP:](self, "handleCertificateResponse:fromTCP:", v8, 1);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpSocket](self, "tcpSocket"));
      v13 = v12;
      if ( v12 == v7 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
        objc_release(v14);
        objc_release(v13);
        if ( v10 == (DLWDotSocket *)v14 )
        {
          -[DLWDNSCryptSocket setCurrentTCPRequest:](self, "setCurrentTCPRequest:", 0);
          if ( ((unsigned int)objc_msgSend(v7, "connected") & 1) == 0 )
            -[DLWDNSCryptSocket setTcpSocket:](self, "setTcpSocket:", 0);
          -[DLWDNSCryptSocket startNextTCPRequest](self, "startNextTCPRequest");
        }
      }
      else
      {
        objc_release(v12);
      }
    }
    objc_release(v10);
  }
LABEL_11:
  objc_release(v8);
  objc_release(v7);
}