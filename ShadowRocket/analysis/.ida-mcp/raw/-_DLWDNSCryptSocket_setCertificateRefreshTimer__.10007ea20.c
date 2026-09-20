// -[DLWDNSCryptSocket setCertificateRefreshTimer:] @ 0x10007ea20 size=0x14
void __cdecl -[DLWDNSCryptSocket setCertificateRefreshTimer:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_certificateRefreshTimer, a3);
}