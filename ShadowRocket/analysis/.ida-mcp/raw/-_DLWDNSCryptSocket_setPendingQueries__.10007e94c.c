// -[DLWDNSCryptSocket setPendingQueries:] @ 0x10007e94c size=0x14
void __cdecl -[DLWDNSCryptSocket setPendingQueries:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingQueries, a3);
}