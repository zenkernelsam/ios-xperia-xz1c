// -[DLWDNSCryptSocket invalidateCertificateTimers] @ 0x10007b70c size=0x6c
void __cdecl -[DLWDNSCryptSocket invalidateCertificateTimers](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateFetchTimer](self, "certificateFetchTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWDNSCryptSocket setCertificateFetchTimer:](self, "setCertificateFetchTimer:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateRefreshTimer](self, "certificateRefreshTimer"));
  -[DLWDispatchTimer stop](v4, "stop");
  objc_release(v4);
  -[DLWDNSCryptSocket setCertificateRefreshTimer:](self, "setCertificateRefreshTimer:", 0);
}