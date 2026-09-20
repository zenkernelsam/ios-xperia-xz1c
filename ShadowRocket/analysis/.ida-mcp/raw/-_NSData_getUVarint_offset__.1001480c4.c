// -[NSData getUVarint:offset:] @ 0x1001480c4
unsigned __int64 __cdecl -[NSData getUVarint:offset:](NSData *self, SEL a2, unsigned __int64 *a3, unsigned __int64 a4)
{
  if ( -[NSData length](self, "length") > a4 )
  {
    *a3 = 1LL << (*((_BYTE *)-[NSData bytes](objc_retainAutorelease(self), "bytes") + a4) >> 6);
    if ( -[NSData length](self, "length") >= *a3 + a4 )
      return sub_100148158();
  }
  *a3 = 0;
  return 0;
}
