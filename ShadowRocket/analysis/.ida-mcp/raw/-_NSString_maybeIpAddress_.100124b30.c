// -[NSString maybeIpAddress] @ 0x100124b30
bool __cdecl -[NSString maybeIpAddress](NSString *self, SEL a2)
{
  NSUInteger v3; // x0
  bool result; // w0
  size_t v5; // x20
  unsigned int v6; // w0
  unsigned int v7; // w8
  unsigned int v8; // w8

  v3 = -[NSString length](self, "length");
  if ( v3 < 2 )
    return 0;
  v5 = v3;
  v6 = -[NSString characterAtIndex:](self, "characterAtIndex:", v3 - 1);
  if ( v6 - 48 < 0xA )
    return 1;
  v7 = v6;
  result = 0;
  v8 = v7 - 65;
  if ( v8 <= 0x25 && ((1LL << v8) & 0x3F0000003FLL) != 0 )
  {
    if ( v5 >= 5 )
      v5 = 5;
    return memchr((void *)-[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), 58, v5) != 0;
  }
  return result;
}
