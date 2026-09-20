// -[DLWDNSCryptSocket cancelCertificateFetchTimeout] @ 0x10007b484 size=0x30
void __cdecl -[DLWDNSCryptSocket cancelCertificateFetchTimeout](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDispatchTimer *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateFetchTimer](self, "certificateFetchTimer"));
  -[DLWDispatchTimer startAtForever](v2, "startAtForever");
  objc_release(v2);
}