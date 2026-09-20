// -[DLWDNSCryptSocket certificateFetchFailed:] @ 0x10007d318 size=0x164
void __cdecl -[DLWDNSCryptSocket certificateFetchFailed:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  id v6; // x22
  time_t v7; // x21
  DLWDNSCryptSession *v8; // x22
  DLWDNSCryptSession *v9; // x23
  unsigned int v10; // w24

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
    -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("dnscrypt <%@> certificate fetch failed => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  -[DLWDNSCryptSocket cancelCertificateFetchTimeout](self, "cancelCertificateFetchTimeout");
  -[DLWDNSCryptSocket setFetchingCertificate:](self, "setFetchingCertificate:", 0);
  -[DLWDNSCryptSocket setWaitingForCertificateRefresh:](self, "setWaitingForCertificateRefresh:", 0);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  v7 = time(0);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  if ( !-[DLWDNSCryptSession isReady](v8, "isReady") )
  {
    objc_release(v8);
    goto LABEL_7;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  v10 = -[DLWDNSCryptSession certificateNotAfter](v9, "certificateNotAfter");
  objc_release(v9);
  objc_release(v8);
  if ( v7 >= v10 )
  {
LABEL_7:
    -[DLWDNSCryptSocket notifyCloseWithReason:](self, "notifyCloseWithReason:", v4);
    goto LABEL_8;
  }
  -[DLWDNSCryptSocket flushQueuedQueries](self, "flushQueuedQueries");
  -[DLWDNSCryptSocket scheduleCertificateRefreshAfter:](self, "scheduleCertificateRefreshAfter:", 60.0);
LABEL_8:
  objc_release(v4);
}