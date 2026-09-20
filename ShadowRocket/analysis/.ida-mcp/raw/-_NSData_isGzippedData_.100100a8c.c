// -[NSData isGzippedData] @ 0x100100a8c
bool __cdecl -[NSData isGzippedData](NSData *self, SEL a2)
{
  unsigned __int8 *v3; // x19

  v3 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
  return -[NSData length](self, "length") >= 2 && *v3 == 31 && v3[1] == 139;
}
