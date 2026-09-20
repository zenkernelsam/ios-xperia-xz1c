// -[DLWIcmpTunnel unreachableIcmpPacket:] @ 0x10004746c size=0x114
void __cdecl -[DLWIcmpTunnel unreachableIcmpPacket:](DLWIcmpTunnel *self, SEL a2, id a3)
{
  id v3; // x21
  NSMutableData *v4; // x19
  char *v5; // x20
  _DWORD *v6; // x22
  __int128 v7; // q0
  DLWPacketTunnelProvider *v8; // x20

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 48));
  v5 = -[NSMutableData mutableBytes](objc_retainAutorelease(v4), "mutableBytes");
  v6 = objc_msgSend(objc_retainAutorelease(v3), "bytes");
  objc_release(v3);
  v7 = *(_OWORD *)v6;
  *((_DWORD *)v5 + 4) = v6[4];
  *(_OWORD *)v5 = v7;
  *(int32x2_t *)(v5 + 12) = vrev64_s32(*(int32x2_t *)(v5 + 12));
  v5[9] = 1;
  *((_WORD *)v5 + 1) = bswap32((unsigned int)-[NSMutableData length](v4, "length")) >> 16;
  *((_DWORD *)v5 + 5) = 771;
  *((_WORD *)v5 + 5) = 0;
  *((_WORD *)v5 + 5) = sub_1000210C0(v5, *v5 & 0xF);
  *((_WORD *)v5 + 11) = sub_100021068(v5 + 20, (unsigned int)-[NSMutableData length](v4, "length") - 20);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:protocol:](v8, "writePacket:protocol:", v4, 2);
  objc_release(v8);
  objc_release(v4);
}