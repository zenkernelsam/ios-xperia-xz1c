// -[DLWPacketTunnelProvider rejectPacket4:type:] @ 0x100105a40 size=0x154
void __cdecl -[DLWPacketTunnelProvider rejectPacket4:type:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        unsigned __int8 a4)
{
  int v4; // w23
  id v6; // x22
  NSMutableData *v7; // x20
  char *v8; // x21
  _DWORD *v9; // x0
  int v10; // w8
  char v11; // w8
  char v12; // w8
  _DWORD *v13; // x24
  __int128 v14; // q0

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 56));
  v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes");
  v9 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v10 = v9[4];
  *(_OWORD *)v8 = *(_OWORD *)v9;
  *((_DWORD *)v8 + 4) = v10;
  *((_QWORD *)v8 + 6) = *(_QWORD *)((char *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + 20);
  v8[9] = 1;
  *((_WORD *)v8 + 1) = bswap32((unsigned int)-[NSMutableData length](v7, "length")) >> 16;
  *(int32x2_t *)(v8 + 12) = vrev64_s32(*(int32x2_t *)(v8 + 12));
  if ( v4 )
    v11 = 11;
  else
    v11 = 3;
  v8[20] = v11;
  if ( v4 )
    v12 = 0;
  else
    v12 = 3;
  v8[21] = v12;
  *((_DWORD *)v8 + 6) = 0;
  v13 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  objc_release(v6);
  v14 = *(_OWORD *)v13;
  *((_DWORD *)v8 + 11) = v13[4];
  *(_OWORD *)(v8 + 28) = v14;
  *((_WORD *)v8 + 5) = 0;
  *((_WORD *)v8 + 5) = sub_1000210C0(v8, *v8 & 0xF);
  *((_WORD *)v8 + 11) = 0;
  *((_WORD *)v8 + 11) = sub_100021068(v8 + 20, (unsigned int)-[NSMutableData length](v7, "length") - 20);
  -[DLWPacketTunnelProvider writePacket:protocol:](self, "writePacket:protocol:", v7, 2);
  objc_release(v7);
}