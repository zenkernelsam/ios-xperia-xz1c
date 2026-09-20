// -[NSData dlw_isEncryptedNetworkData] @ 0x10000e1fc
bool __cdecl -[NSData dlw_isEncryptedNetworkData](NSData *self, SEL a2)
{
  _DWORD *v4; // x0

  if ( -[NSData length](self, "length") < 7 )
    return 0;
  v4 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
  return *v4 == 1163349060 && *(_DWORD *)((char *)v4 + 3) == 826494533;
}
