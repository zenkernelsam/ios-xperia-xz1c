// -[DLWDNSCryptSocket setQueuedQueries:] @ 0x10007e928 size=0x14
void __cdecl -[DLWDNSCryptSocket setQueuedQueries:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queuedQueries, a3);
}