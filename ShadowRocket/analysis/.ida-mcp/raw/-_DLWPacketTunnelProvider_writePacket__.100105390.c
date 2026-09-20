// -[DLWPacketTunnelProvider writePacket:] @ 0x100105390 size=0x10c
void __cdecl -[DLWPacketTunnelProvider writePacket:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v3; // x20
  id v5; // x0
  id v6; // x21
  id v7; // x0
  __int64 v8; // x3
  void *v9; // x20
  void *v10; // x19
  NSArray *v11; // x21
  void *v12; // [xsp+0h] [xbp-30h] BYREF

  v3 = a3;
  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(v3);
  LODWORD(v3) = *(_BYTE *)objc_msgSend(v6, "bytes") & 0xF0;
  v7 = objc_alloc((Class)&OBJC_CLASS___NEPacket);
  if ( (_DWORD)v3 == 64 )
    v8 = 2;
  else
    v8 = 30;
  v9 = objc_msgSend(v7, "initWithData:protocolFamily:", v6, v8);
  objc_release(v6);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
    v12 = v9;
    v11 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v12, 1));
    objc_msgSend(v10, "writePacketObjects:", v11);
    objc_release(v11);
    objc_release(v10);
  }
  objc_release(v9);
}