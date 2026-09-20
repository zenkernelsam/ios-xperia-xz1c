// -[DLWUdpTunnel fakeStunPacket6:fakeIp:] @ 0x1001b8e68 size=0x26c
void __cdecl -[DLWUdpTunnel fakeStunPacket6:fakeIp:](DLWUdpTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  NSMutableData *v7; // x21
  _OWORD *v8; // x22
  _OWORD *v9; // x0
  __int128 v10; // q0
  __int128 v11; // q1
  int v12; // w8
  __int128 v13; // q2
  __int128 v14; // q0
  unsigned __int64 v15; // t2
  char *v16; // x23
  char *v17; // x25
  DLWLogger *v18; // x24
  char *v19; // x24
  char *v20; // x8
  __int64 i; // x9
  DLWPacketTunnelProvider *v22; // x22

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 92));
  v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes");
  v9 = objc_msgSend(objc_retainAutorelease(v5), "bytes");
  v10 = v9[1];
  v11 = v9[2];
  v12 = *((_DWORD *)v9 + 16);
  v8[3] = v9[3];
  v13 = *v9;
  *((_DWORD *)v8 + 16) = v12;
  v8[1] = v10;
  v8[2] = v11;
  *v8 = v13;
  *((_DWORD *)v8 + 12) = 402653441;
  *((_DWORD *)v8 + 17) = 335552512;
  *((_WORD *)v8 + 36) = 512;
  *((_WORD *)v8 + 2) = bswap32((unsigned int)-[NSMutableData length](v7, "length") - 40) >> 16;
  v14 = *(_OWORD *)((char *)v8 + 24);
  *(_OWORD *)((char *)v8 + 24) = *(_OWORD *)((char *)v8 + 8);
  *(_OWORD *)((char *)v8 + 8) = v14;
  HIDWORD(v15) = *((_DWORD *)v8 + 10);
  LODWORD(v15) = HIDWORD(v15);
  *((_DWORD *)v8 + 10) = v15 >> 16;
  *((_WORD *)v8 + 22) = 13312;
  v16 = -[NSMutableData length](v7, "length");
  v17 = &v16[(_QWORD)v8];
  if ( !objc_msgSend(v6, "length") )
  {
    v19 = v17 - 16;
LABEL_7:
    *(_OWORD *)v19 = *(_OWORD *)((char *)v8 + 24);
    goto LABEL_8;
  }
  if ( byte_100804E10 == 1 )
  {
    v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("udp tunnel stun-response-ipv6 = %@"), v6);
    objc_release(v18);
  }
  v19 = v17 - 16;
  if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), v17 - 16) != 1 )
    goto LABEL_7;
LABEL_8:
  *((_WORD *)v17 - 9) = *((_WORD *)v8 + 21) ^ 0x1221;
  *((_DWORD *)v17 - 4) ^= 0x42A41221u;
  v20 = v16 - 12;
  for ( i = 56; i != 68; ++i )
    (v20++)[(_QWORD)v8] ^= *((_BYTE *)v8 + i);
  *((_WORD *)v8 + 23) = 0;
  *((_WORD *)v8 + 23) = sub_100021188(v8);
  v22 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:protocol:](v22, "writePacket:protocol:", v7, 30);
  objc_release(v22);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
}