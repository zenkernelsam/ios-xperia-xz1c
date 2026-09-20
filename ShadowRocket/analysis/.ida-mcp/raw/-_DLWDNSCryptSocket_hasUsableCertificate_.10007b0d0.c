// -[DLWDNSCryptSocket hasUsableCertificate] @ 0x10007b0d0 size=0xb8
bool __cdecl -[DLWDNSCryptSocket hasUsableCertificate](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDNSCryptSession *v3; // x20
  unsigned int v4; // w21
  time_t v5; // x21
  DLWDNSCryptSession *v6; // x20
  bool v7; // w19
  DLWDNSCryptSession *v8; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  v4 = -[DLWDNSCryptSession isReady](v3, "isReady");
  objc_release(v3);
  if ( !v4 )
    return 0;
  v5 = time(0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  if ( v5 >= -[DLWDNSCryptSession certificateNotBefore](v6, "certificateNotBefore") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
    v7 = v5 < (unsigned __int64)-[DLWDNSCryptSession certificateNotAfter](v8, "certificateNotAfter");
    objc_release(v8);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v6);
  return v7;
}