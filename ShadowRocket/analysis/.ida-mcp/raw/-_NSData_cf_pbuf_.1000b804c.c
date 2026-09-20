// -[NSData cf_pbuf] @ 0x1000b804c
pbuf *__cdecl -[NSData cf_pbuf](NSData *self, SEL a2)
{
  pbuf *v3; // x20

  v3 = (pbuf *)pbuf_alloc(0, (unsigned __int16)-[NSData length](self, "length"), 640);
  pbuf_take(
    v3,
    -[NSData bytes](objc_retainAutorelease(self), "bytes"),
    (unsigned __int16)-[NSData length](self, "length"));
  return v3;
}
