// -[NSData udpPayloadBytes] @ 0x10001eb0c
const void *__cdecl -[NSData udpPayloadBytes](NSData *self, SEL a2)
{
  const void *v3; // x20

  v3 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
  return (char *)-[NSData udpHeaderLength](self, "udpHeaderLength") + (_QWORD)v3;
}
