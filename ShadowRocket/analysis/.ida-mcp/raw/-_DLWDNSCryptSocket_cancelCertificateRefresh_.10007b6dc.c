// -[DLWDNSCryptSocket cancelCertificateRefresh] @ 0x10007b6dc size=0x30
void __cdecl -[DLWDNSCryptSocket cancelCertificateRefresh](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDispatchTimer *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateRefreshTimer](self, "certificateRefreshTimer"));
  -[DLWDispatchTimer startAtForever](v2, "startAtForever");
  objc_release(v2);
}