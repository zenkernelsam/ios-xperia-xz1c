// -[DLWTunnelControlChannel updateAddress] @ 0x1001dcad0 size=0xa0
void __cdecl -[DLWTunnelControlChannel updateAddress](DLWTunnelControlChannel *self, SEL a2)
{
  NSData *v3; // x20
  __int64 v4; // [xsp+4h] [xbp-4Ch] BYREF
  int v5; // [xsp+14h] [xbp-3Ch]
  _DWORD v6[2]; // [xsp+28h] [xbp-28h] BYREF
  __int64 v7; // [xsp+30h] [xbp-20h]

  sub_100045F40(&v4, self, a2);
  v7 = 0;
  v6[0] = 1342177808;
  v6[1] = v5;
  v3 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v6, 16));
  -[DLWTunnelControlChannel setAddress:](self, "setAddress:", v3);
  objc_release(v3);
}