// -[NSData getU32:range:] @ 0x10019075c
bool __cdecl -[NSData getU32:range:](NSData *self, SEL a2, unsigned int *a3, _NSRange a4)
{
  NSUInteger length; // x20
  NSUInteger location; // x21
  NSUInteger v8; // x24
  NSUInteger v9; // x22

  length = a4.length;
  location = a4.location;
  v8 = 2 * a4.length;
  v9 = -[NSData length](self, "length");
  if ( v8 <= v9 )
  {
    -[NSData getBytes:range:](self, "getBytes:range:", a3, location, length);
    *a3 = bswap32(*a3);
  }
  return v8 <= v9;
}
