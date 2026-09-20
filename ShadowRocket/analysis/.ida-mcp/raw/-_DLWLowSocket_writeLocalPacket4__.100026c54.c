// -[DLWLowSocket writeLocalPacket4:] @ 0x100026c54 size=0xe4
void __cdecl -[DLWLowSocket writeLocalPacket4:](DLWLowSocket *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x19
  _WORD *v7; // x20
  int v8; // w8
  DLWPacketTunnelProvider *v9; // x20

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "mutableBytes");
  v7[5] = 0;
  v7[5] = sub_1000210C0(v7, *(_BYTE *)v7 & 0xF);
  v8 = *((unsigned __int8 *)v7 + 9);
  if ( v8 == 17 )
  {
    v7[13] = 0;
    v7[13] = sub_100021108(v7);
  }
  else if ( v8 == 6 )
  {
    if ( *((unsigned __int8 *)v7 + 32) >= 0x10u )
      sub_100025524(v7 + 10, -[DLWLowSocket mtu](self, "mtu"), 4LL * (*(_BYTE *)v7 & 0xF));
    v7[18] = 0;
    v7[18] = sub_100021108(v7);
  }
  v9 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:](v9, "writePacket:", v6);
  objc_release(v6);
  objc_release(v9);
}