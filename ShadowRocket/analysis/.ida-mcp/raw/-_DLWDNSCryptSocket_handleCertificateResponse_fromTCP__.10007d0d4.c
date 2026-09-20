// -[DLWDNSCryptSocket handleCertificateResponse:fromTCP:] @ 0x10007d0d4 size=0x244
void __cdecl -[DLWDNSCryptSocket handleCertificateResponse:fromTCP:](DLWDNSCryptSocket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w22
  id v6; // x19
  int v7; // w21
  DLWDNSCryptSession *v8; // x23
  unsigned __int8 v9; // w24
  id v10; // x21
  DLWLogger *v11; // x22
  id v12; // x23
  DLWDNSCryptSession *v13; // x24
  void *v14; // x25
  DLWDNSCryptSession *v15; // x26
  void *v16; // x22
  id v17; // [xsp+18h] [xbp-48h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  if ( -[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate") )
  {
    v7 = sub_10007A814(v6);
    if ( v7 == -[DLWDNSCryptSocket certificateQueryId](self, "certificateQueryId") )
    {
      if ( v4 || !(unsigned int)sub_10007A7C0(v6) )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
        v17 = 0;
        v9 = -[DLWDNSCryptSession updateCertificateFromDNSResponse:error:](
               v8,
               "updateCertificateFromDNSResponse:error:",
               v6,
               &v17);
        v10 = objc_retain(v17);
        objc_release(v8);
        if ( (v9 & 1) != 0 )
        {
          if ( byte_100804E10 == 1 )
          {
            v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
            v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
            v14 = (void *)-[DLWDNSCryptSession certificateSerial](v13, "certificateSerial");
            v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
            -[DLWLogger log:format:](
              v11,
              "log:format:",
              3,
              CFSTR("dnscrypt <%@> certificate serial => %u expires => %u"),
              v12,
              v14,
              -[DLWDNSCryptSession certificateNotAfter](v15, "certificateNotAfter"));
            objc_release(v15);
            objc_release(v13);
            objc_release(v12);
            objc_release(v11);
          }
          -[DLWDNSCryptSocket cancelCertificateFetchTimeout](self, "cancelCertificateFetchTimeout");
          -[DLWDNSCryptSocket setFetchingCertificate:](self, "setFetchingCertificate:", 0);
          -[DLWDNSCryptSocket setWaitingForCertificateRefresh:](self, "setWaitingForCertificateRefresh:", 0);
          -[DLWDNSCryptSocket notifyConnectedIfNeeded](self, "notifyConnectedIfNeeded");
          -[DLWDNSCryptSocket flushQueuedQueries](self, "flushQueuedQueries");
          -[DLWDNSCryptSocket scheduleNextCertificateRefresh](self, "scheduleNextCertificateRefresh");
        }
        else if ( v4 )
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "localizedDescription"));
          -[DLWDNSCryptSocket certificateFetchFailed:](self, "certificateFetchFailed:", v16);
          objc_release(v16);
        }
        else
        {
          -[DLWDNSCryptSocket cancelCertificateFetchTimeout](self, "cancelCertificateFetchTimeout");
          -[DLWDNSCryptSocket enqueueCertificateTCPForGeneration:](
            self,
            "enqueueCertificateTCPForGeneration:",
            -[DLWDNSCryptSocket certificateGeneration](self, "certificateGeneration"));
        }
        objc_release(v10);
      }
      else
      {
        -[DLWDNSCryptSocket cancelCertificateFetchTimeout](self, "cancelCertificateFetchTimeout");
        -[DLWDNSCryptSocket enqueueCertificateTCPForGeneration:](
          self,
          "enqueueCertificateTCPForGeneration:",
          -[DLWDNSCryptSocket certificateGeneration](self, "certificateGeneration"));
      }
    }
    else if ( v4 )
    {
      -[DLWDNSCryptSocket certificateFetchFailed:](
        self,
        "certificateFetchFailed:",
        CFSTR("unexpected certificate response identifier"));
    }
  }
  objc_release(v6);
}