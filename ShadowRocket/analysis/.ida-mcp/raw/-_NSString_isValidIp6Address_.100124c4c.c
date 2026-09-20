// -[NSString isValidIp6Address] @ 0x100124c4c
bool __cdecl -[NSString isValidIp6Address](NSString *self, SEL a2)
{
  NSUInteger v3; // x0
  __int64 v5; // [xsp+0h] [xbp-20h] BYREF

  v3 = -[NSString length](self, "length");
  if ( v3 )
    LOBYTE(v3) = inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), &v5) == 1;
  return v3;
}
