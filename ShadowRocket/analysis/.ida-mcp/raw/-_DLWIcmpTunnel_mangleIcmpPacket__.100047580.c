// -[DLWIcmpTunnel mangleIcmpPacket:] @ 0x100047580 size=0xe0
void __cdecl -[DLWIcmpTunnel mangleIcmpPacket:](DLWIcmpTunnel *self, SEL a2, id a3)
{
  id v3; // x19
  char *v4; // x0
  char *v5; // x20
  int v6; // w8
  char *v7; // x21
  char v8; // w8
  DLWPacketTunnelProvider *v9; // x20

  v3 = objc_retain(objc_retainAutorelease(a3));
  v4 = (char *)objc_msgSend(v3, "mutableBytes");
  v5 = v4;
  v7 = v4 + 20;
  v6 = (unsigned __int8)v4[20];
  *(int32x2_t *)(v4 + 12) = vrev64_s32(*(int32x2_t *)(v4 + 12));
  switch ( v6 )
  {
    case 8:
      v8 = 0;
      goto LABEL_7;
    case 15:
      v8 = 16;
      goto LABEL_7;
    case 13:
      v8 = 14;
LABEL_7:
      *v7 = v8;
      break;
  }
  *((_WORD *)v4 + 5) = 0;
  *((_WORD *)v4 + 11) = 0;
  *((_WORD *)v4 + 5) = sub_1000210C0(v4, *v4 & 0xF);
  *((_WORD *)v5 + 11) = sub_100021068(v7, (unsigned int)objc_msgSend(v3, "length") - 20);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:protocol:](v9, "writePacket:protocol:", v3, 2);
  objc_release(v3);
  objc_release(v9);
}