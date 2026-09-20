// -[DLWDNSCryptSocket isConnecting] @ 0x10007ae78 size=0x44
bool __cdecl -[DLWDNSCryptSocket isConnecting](DLWDNSCryptSocket *self, SEL a2)
{
  if ( -[DLWDNSBaseSocket pending](self, "pending")
    || -[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate") )
  {
    return 1;
  }
  else
  {
    return -[DLWDNSCryptSocket waitingForCertificateRefresh](self, "waitingForCertificateRefresh");
  }
}