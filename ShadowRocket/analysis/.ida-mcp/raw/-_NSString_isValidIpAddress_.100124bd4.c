// -[NSString isValidIpAddress] @ 0x100124bd4
bool __cdecl -[NSString isValidIpAddress](NSString *self, SEL a2)
{
  int v3; // w0
  const char *v4; // x19
  _BYTE v6[16]; // [xsp+0h] [xbp-20h] BYREF

  if ( -[NSString length](self, "length") >= 2 )
  {
    v4 = -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String");
    v3 = inet_pton(2, v4, v6);
    if ( v3 != 1 )
      LOBYTE(v3) = inet_pton(30, v4, v6) == 1;
  }
  else
  {
    LOBYTE(v3) = 0;
  }
  return v3;
}
