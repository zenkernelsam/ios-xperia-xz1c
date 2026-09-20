// -[DLWDNSCryptSocket scheduleNextCertificateRefresh] @ 0x10007d748 size=0xbc
void __cdecl -[DLWDNSCryptSocket scheduleNextCertificateRefresh](DLWDNSCryptSocket *self, SEL a2)
{
  time_t v3; // x0
  __int64 v4; // x20
  DLWDNSCryptSession *v5; // x21
  double v6; // d8
  double v7; // d0
  double v8; // d0
  double v9; // d0

  v3 = time(0);
  if ( v3 == -1 )
  {
    v7 = 60.0;
  }
  else
  {
    v4 = v3;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
    v6 = (double)-[DLWDNSCryptSession certificateNotAfter](v5, "certificateNotAfter") - (double)v4;
    objc_release(v5);
    v7 = 0.0;
    if ( v6 > 0.0 )
    {
      v8 = v6 * 0.5;
      if ( v6 * 0.5 > 300.0 )
        v8 = 300.0;
      v9 = v6 - v8;
      if ( v9 > 3600.0 )
        v9 = 3600.0;
      v7 = fmax(v9, 1.0);
    }
  }
  -[DLWDNSCryptSocket scheduleCertificateRefreshAfter:](self, "scheduleCertificateRefreshAfter:", v7);
}