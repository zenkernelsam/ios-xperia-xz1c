// -[NSData udpHeaderLength] @ 0x10001ea70
unsigned __int64 __cdecl -[NSData udpHeaderLength](NSData *self, SEL a2)
{
  if ( (*(_BYTE *)-[NSData bytes](objc_retainAutorelease(self), "bytes") & 0xF0) == 0x40 )
    return 28;
  else
    return 48;
}
