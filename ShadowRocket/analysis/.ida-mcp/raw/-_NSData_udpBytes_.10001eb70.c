// -[NSData udpBytes] @ 0x10001eb70
const void *__cdecl -[NSData udpBytes](NSData *self, SEL a2)
{
  char v3; // w20
  char *v4; // x0
  __int64 v5; // x8

  v3 = *(_BYTE *)-[NSData bytes](objc_retainAutorelease(self), "bytes");
  v4 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
  v5 = 40;
  if ( (v3 & 0xF0) == 0x40 )
    v5 = 20;
  return &v4[v5];
}
