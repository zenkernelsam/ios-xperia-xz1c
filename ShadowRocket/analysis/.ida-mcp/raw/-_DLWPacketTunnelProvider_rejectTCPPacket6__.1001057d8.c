// -[DLWPacketTunnelProvider rejectTCPPacket6:] @ 0x1001057d8 size=0x204
void __cdecl -[DLWPacketTunnelProvider rejectTCPPacket6:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  void *v4; // x19
  unsigned __int16 *v5; // x21
  unsigned __int8 *v6; // x0
  unsigned int v7; // w23
  unsigned int v8; // w24
  char *v9; // x21
  _DWORD *v10; // x0
  __int128 v11; // q0
  unsigned __int64 v12; // t2
  unsigned int v13; // w8
  unsigned int v14; // w8
  char v15; // w8
  void *v16; // x20
  NSArray *v17; // x21
  NSNumber *v18; // x22
  NSArray *v19; // x23
  NSNumber *v20; // [xsp+0h] [xbp-60h] BYREF
  void *v21; // [xsp+8h] [xbp-58h] BYREF
  __int128 v22; // [xsp+10h] [xbp-50h]

  v4 = objc_msgSend(a3, "mutableCopy");
  v5 = (unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v6 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v7 = v5[2];
  v8 = v6[52];
  objc_msgSend(v4, "setLength:", 60);
  v9 = (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v10 = objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v22 = *(_OWORD *)(v9 + 8);
  v11 = v22;
  *(_OWORD *)(v9 + 8) = *(_OWORD *)(v9 + 24);
  *(_OWORD *)(v9 + 24) = v11;
  *((_WORD *)v9 + 2) = 5120;
  HIDWORD(v12) = v10[10];
  LODWORD(v12) = HIDWORD(v12);
  v10[10] = v12 >> 16;
  v13 = *((unsigned __int8 *)v10 + 53);
  if ( (v13 & 0x10) != 0 )
  {
    v10[11] = v10[12];
    v10[12] = 0;
    v15 = 4;
  }
  else
  {
    v14 = bswap32(bswap32(v10[11]) - ((v8 >> 2) & 0x3C) + (bswap32(v7) >> 16) + (v13 & 1) + ((v13 >> 1) & 1));
    v10[11] = 0;
    v10[12] = v14;
    v15 = 20;
  }
  *((_BYTE *)v10 + 53) = v15;
  *((_BYTE *)v10 + 52) = v10[13] & 0xF | 0x50;
  *(_DWORD *)((char *)v10 + 54) = 0;
  *((_WORD *)v10 + 29) = 0;
  *((_WORD *)v10 + 28) = sub_100021188(v9);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
  v21 = v4;
  v17 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v21, 1));
  v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 30));
  v20 = v18;
  v19 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v20, 1));
  objc_msgSend(v16, "writePackets:withProtocols:", v17, v19);
  objc_release(v19);
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  objc_release(v4);
}