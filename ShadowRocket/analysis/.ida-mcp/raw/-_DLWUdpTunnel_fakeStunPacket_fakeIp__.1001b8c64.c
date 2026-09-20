// -[DLWUdpTunnel fakeStunPacket:fakeIp:] @ 0x1001b8c64 size=0x204
void __cdecl -[DLWUdpTunnel fakeStunPacket:fakeIp:](DLWUdpTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x22
  NSMutableData *v7; // x20
  char *v8; // x21
  __int128 *v9; // x23
  __int128 v10; // q0
  __int128 v11; // q1
  char *v12; // x23
  unsigned __int64 v13; // t2
  char *v14; // x0
  char *v15; // x24
  DLWLogger *v16; // x22
  DLWPacketTunnelProvider *v17; // x21

  v5 = objc_retain(a4);
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 60));
  v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes");
  v9 = (__int128 *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  objc_release(v6);
  v10 = v9[2];
  v11 = *v9;
  *((_OWORD *)v8 + 1) = v9[1];
  *((_OWORD *)v8 + 2) = v10;
  *(_OWORD *)v8 = v11;
  v12 = v8 + 16;
  *((_DWORD *)v8 + 7) = 201326849;
  *((_DWORD *)v8 + 12) = 134225920;
  *((_WORD *)v8 + 26) = 256;
  *((_WORD *)v8 + 1) = bswap32((unsigned int)-[NSMutableData length](v7, "length")) >> 16;
  *(int32x2_t *)(v8 + 12) = vrev64_s32(*(int32x2_t *)(v8 + 12));
  HIDWORD(v13) = *((_DWORD *)v8 + 5);
  LODWORD(v13) = HIDWORD(v13);
  *((_DWORD *)v8 + 5) = v13 >> 16;
  *((_WORD *)v8 + 12) = 10240;
  v14 = -[NSMutableData length](v7, "length");
  v15 = &v14[(_QWORD)v8];
  *(_WORD *)&v14[(_QWORD)v8 - 6] = *((_WORD *)v8 + 11) ^ 0x1221;
  if ( objc_msgSend(v5, "length") )
  {
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("udp tunnel stun-response-ip = %@"), v5);
      objc_release(v16);
    }
    if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v5), "UTF8String"), v15 - 4) == 1 )
      v12 = v15 - 4;
  }
  *((_DWORD *)v15 - 1) = *(_DWORD *)v12 ^ 0x42A41221;
  *((_WORD *)v8 + 5) = 0;
  *((_WORD *)v8 + 5) = sub_1000210C0(v8, *v8 & 0xF);
  *((_WORD *)v8 + 13) = 0;
  *((_WORD *)v8 + 13) = sub_100021108(v8);
  v17 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:protocol:](v17, "writePacket:protocol:", v7, 2);
  objc_release(v17);
  objc_release(v7);
  objc_release(v5);
}