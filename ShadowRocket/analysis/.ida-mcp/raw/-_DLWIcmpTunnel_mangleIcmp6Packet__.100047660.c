// -[DLWIcmpTunnel mangleIcmp6Packet:] @ 0x100047660 size=0xdc
void __cdecl -[DLWIcmpTunnel mangleIcmp6Packet:](DLWIcmpTunnel *self, SEL a2, id a3)
{
  id v3; // x19
  char *v4; // x0
  int v5; // w8
  char v6; // w8
  DLWPacketTunnelProvider *v7; // x20
  __int128 v8; // [xsp+0h] [xbp-30h]

  v3 = objc_retain(objc_retainAutorelease(a3));
  v4 = (char *)objc_msgSend(v3, "mutableBytes");
  v8 = *(_OWORD *)(v4 + 24);
  *(_OWORD *)(v4 + 24) = *(_OWORD *)(v4 + 8);
  *(_OWORD *)(v4 + 8) = v8;
  v5 = (unsigned __int8)v4[40];
  if ( v5 == 128 )
  {
    v6 = -127;
    goto LABEL_5;
  }
  if ( v5 == 139 )
  {
    v6 = -116;
LABEL_5:
    v4[40] = v6;
  }
  *((_WORD *)v4 + 21) = 0;
  *((_WORD *)v4 + 21) = sub_100021188(v4);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance", v8));
  -[DLWPacketTunnelProvider writePacket:protocol:](v7, "writePacket:protocol:", v3, 30);
  objc_release(v3);
  objc_release(v7);
}