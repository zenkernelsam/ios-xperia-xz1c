// -[DLWPacketTunnelProvider rejectTCPPacket4:] @ 0x10010558c size=0x24c
void __cdecl -[DLWPacketTunnelProvider rejectTCPPacket4:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  void *v4; // x19
  unsigned __int16 *v5; // x21
  __int64 v6; // x23
  unsigned __int8 *v7; // x0
  unsigned int v8; // w24
  unsigned int v9; // w25
  char *v10; // x21
  _DWORD *v11; // x22
  unsigned __int64 v12; // t2
  unsigned int v13; // w8
  unsigned int v14; // w8
  char v15; // w8
  void *v16; // x20
  NSArray *v17; // x21
  NSNumber *v18; // x22
  NSArray *v19; // x23
  NSNumber *v20; // [xsp+8h] [xbp-58h] BYREF
  void *v21; // [xsp+10h] [xbp-50h] BYREF

  v4 = objc_msgSend(a3, "mutableCopy");
  v5 = (unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v6 = 4LL * (*(_BYTE *)v5 & 0xF);
  v7 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v8 = v5[1];
  v9 = v7[v6 + 12];
  objc_msgSend(v4, "setLength:", 40);
  v10 = (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v11 = objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  *(int32x2_t *)(v10 + 12) = vrev64_s32(*(int32x2_t *)(v10 + 12));
  *v10 = *v10 & 0xF0 | 5;
  *((_WORD *)v10 + 1) = bswap32((unsigned int)objc_msgSend(v4, "length")) >> 16;
  *((_WORD *)v10 + 5) = 0;
  *((_WORD *)v10 + 5) = sub_1000210C0(v10, *v10 & 0xF);
  HIDWORD(v12) = v11[5];
  LODWORD(v12) = HIDWORD(v12);
  v11[5] = v12 >> 16;
  v13 = *((unsigned __int8 *)v11 + 33);
  if ( (v13 & 0x10) != 0 )
  {
    v11[6] = v11[7];
    v11[7] = 0;
    v15 = 4;
  }
  else
  {
    v14 = bswap32(bswap32(v11[6]) - v6 - ((v9 >> 2) & 0x3C) + (bswap32(v8) >> 16) + (v13 & 1) + ((v13 >> 1) & 1));
    v11[6] = 0;
    v11[7] = v14;
    v15 = 20;
  }
  *((_BYTE *)v11 + 33) = v15;
  *((_BYTE *)v11 + 32) = v11[8] & 0xF | 0x50;
  *(_DWORD *)((char *)v11 + 34) = 0;
  *((_WORD *)v11 + 19) = 0;
  *((_WORD *)v11 + 18) = sub_100021108(v10);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
  v21 = v4;
  v17 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v21, 1));
  v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 2));
  v20 = v18;
  v19 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v20, 1));
  objc_msgSend(v16, "writePackets:withProtocols:", v17, v19);
  objc_release(v19);
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  objc_release(v4);
}