// -[DLWDNSCryptSocket setCertificateFetchTimer:] @ 0x10007e9fc size=0x14
void __cdecl -[DLWDNSCryptSocket setCertificateFetchTimer:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_certificateFetchTimer, a3);
}