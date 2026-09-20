// -[DLWDNSCryptSocket setCurrentTCPRequest:] @ 0x10007e9b4 size=0x14
void __cdecl -[DLWDNSCryptSocket setCurrentTCPRequest:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_currentTCPRequest, a3);
}