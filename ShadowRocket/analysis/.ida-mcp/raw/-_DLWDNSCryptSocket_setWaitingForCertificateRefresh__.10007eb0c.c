// -[DLWDNSCryptSocket setWaitingForCertificateRefresh:] @ 0x10007eb0c size=0x10
void __cdecl -[DLWDNSCryptSocket setWaitingForCertificateRefresh:](DLWDNSCryptSocket *self, SEL a2, bool a3)
{
  self->_waitingForCertificateRefresh = a3;
}