// -[DLWPacketTunnelProvider rejectPacket6:type:] @ 0x100105b94 size=0x148
void __cdecl -[DLWPacketTunnelProvider rejectPacket6:type:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        unsigned __int8 a4)
{
  int v4; // w21
  id v6; // x23
  NSMutableData *v7; // x20
  _OWORD *v8; // x22
  _QWORD *v9; // x0
  __int64 v10; // x8
  __int128 v11; // q0
  __int128 *v12; // x24
  __int128 v13; // q0
  __int128 v14; // q2
  char v15; // w9
  __int128 v16; // [xsp+0h] [xbp-50h]

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 96));
  v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes");
  v9 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v10 = v9[4];
  v11 = *((_OWORD *)v9 + 1);
  *v8 = *(_OWORD *)v9;
  v8[1] = v11;
  *((_QWORD *)v8 + 4) = v10;
  v12 = (__int128 *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  objc_release(v6);
  v13 = *v12;
  v14 = v12[2];
  v8[4] = v12[1];
  v8[5] = v14;
  v8[3] = v13;
  *((_BYTE *)v8 + 6) = 58;
  *((_WORD *)v8 + 2) = 14336;
  v16 = *(_OWORD *)((char *)v8 + 24);
  *(_OWORD *)((char *)v8 + 24) = *(_OWORD *)((char *)v8 + 8);
  *(_OWORD *)((char *)v8 + 8) = v16;
  if ( v4 )
    v15 = 3;
  else
    v15 = 1;
  *((_BYTE *)v8 + 40) = v15;
  *((_BYTE *)v8 + 41) = 4 * (v4 == 0);
  *((_DWORD *)v8 + 11) = 0;
  *((_WORD *)v8 + 21) = 0;
  *((_WORD *)v8 + 21) = sub_100021188(v8);
  -[DLWPacketTunnelProvider writePacket:protocol:](self, "writePacket:protocol:", v7, 30, v16);
  objc_release(v7);
}