// -[DLWDNSCryptSession noteTruncatedUDPResponse] @ 0x10007a384 size=0x1c
void __cdecl -[DLWDNSCryptSession noteTruncatedUDPResponse](DLWDNSCryptSession *self, SEL a2)
{
  unsigned __int64 v2; // x8

  v2 = self->_minimumUDPPacketLength + 64;
  if ( v2 >= 0x4C0 )
    v2 = 1216;
  self->_minimumUDPPacketLength = v2;
}