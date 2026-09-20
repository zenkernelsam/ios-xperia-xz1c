// -[NSData udpHeaderBytes] @ 0x10001ea5c
const void *__cdecl -[NSData udpHeaderBytes](NSData *self, SEL a2)
{
  return -[NSData bytes](objc_retainAutorelease(self), "bytes");
}
