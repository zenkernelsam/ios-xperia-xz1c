// -[DLWDNSCryptSocket beginCertificateFetchUsingTCP:] @ 0x10007c510 size=0x200
void __cdecl -[DLWDNSCryptSocket beginCertificateFetchUsingTCP:](DLWDNSCryptSocket *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  DLWDNSCryptSession *v5; // x21
  unsigned __int64 v6; // x21
  DLWDNSServer *v7; // x22
  DLWDNSCryptStamp *v8; // x23
  NSString *v9; // x24
  id v10; // x25
  NSData *v11; // x22
  DLWDNSPlainSocket *v12; // x20
  NSData *v13; // x21

  v3 = a3;
  if ( !-[DLWDNSCryptSocket closed](self, "closed")
    && !-[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate") )
  {
    -[DLWDNSCryptSocket setFetchingCertificate:](self, "setFetchingCertificate:", 1);
    -[DLWDNSCryptSocket setWaitingForCertificateRefresh:](self, "setWaitingForCertificateRefresh:", 0);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
    -[DLWDNSBaseSocket setPending:](self, "setPending:", (unsigned int)-[DLWDNSCryptSession isReady](v5, "isReady") ^ 1);
    objc_release(v5);
    -[DLWDNSCryptSocket cancelCertificateRefresh](self, "cancelCertificateRefresh");
    -[DLWDNSCryptSocket cancelCertificateFetchTimeout](self, "cancelCertificateFetchTimeout");
    -[DLWDNSCryptSocket setCertificateGeneration:](
      self,
      "setCertificateGeneration:",
      (char *)-[DLWDNSCryptSocket certificateGeneration](self, "certificateGeneration") + 1);
    v6 = -[DLWDNSCryptSocket certificateGeneration](self, "certificateGeneration");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dnsCryptStamp](v7, "dnsCryptStamp"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp providerName](v8, "providerName"));
    v10 = objc_retainAutoreleasedReturnValue((id)sub_10007A444());
    -[DLWDNSCryptSocket setCertificateQuery:](self, "setCertificateQuery:", v10);
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateQuery](self, "certificateQuery"));
    objc_release(v11);
    if ( v11 )
    {
      if ( v3 )
      {
        -[DLWDNSCryptSocket enqueueCertificateTCPForGeneration:](self, "enqueueCertificateTCPForGeneration:", v6);
      }
      else
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket udpSocket](self, "udpSocket"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateQuery](self, "certificateQuery"));
        -[DLWDNSPlainSocket writeData:](v12, "writeData:", v13);
        objc_release(v13);
        objc_release(v12);
        -[DLWDNSCryptSocket scheduleCertificateFetchTimeout](self, "scheduleCertificateFetchTimeout");
      }
    }
    else
    {
      -[DLWDNSCryptSocket certificateFetchFailed:](
        self,
        "certificateFetchFailed:",
        CFSTR("unable to create certificate query"));
    }
  }
}