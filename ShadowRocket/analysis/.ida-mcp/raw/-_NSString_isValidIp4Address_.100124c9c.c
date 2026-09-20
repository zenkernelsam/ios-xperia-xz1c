// -[NSString isValidIp4Address] @ 0x100124c9c
bool __cdecl -[NSString isValidIp4Address](NSString *self, SEL a2)
{
  _BYTE v4[4]; // [xsp+Ch] [xbp-14h] BYREF

  return -[NSString length](self, "length") >= 7
      && inet_pton(2, -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), v4) == 1;
}
