// -[NSData isZippedData] @ 0x100100b84
bool __cdecl -[NSData isZippedData](NSData *self, SEL a2)
{
  unsigned __int8 *v3; // x19

  v3 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
  return -[NSData length](self, "length") >= 2 && *v3 == 120 && v3[1] == 156;
}
