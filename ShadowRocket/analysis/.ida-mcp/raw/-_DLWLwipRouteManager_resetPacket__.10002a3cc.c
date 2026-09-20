// -[DLWLwipRouteManager resetPacket:] @ 0x10002a3cc
void __cdecl -[DLWLwipRouteManager resetPacket:](DLWLwipRouteManager *self, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  unsigned int v5; // w9
  unsigned __int64 v6; // t2
  int v7; // w10
  __int64 v8; // x20
  void *v9; // x20
  unsigned int v10; // w9
  unsigned __int64 v11; // t2
  int v12; // w10
  DLWPacketTunnelProvider *v13; // x21

  v3 = objc_retain(objc_retainAutorelease(a3));
  if ( (*(_BYTE *)objc_msgSend(v3, "mutableBytes") & 0xF0) == 0x40 )
  {
    objc_msgSend(v3, "setLength:", 40);
    v4 = objc_msgSend(objc_retainAutorelease(v3), "mutableBytes");
    *((_WORD *)v4 + 1) = bswap32((unsigned int)objc_msgSend(v3, "length")) >> 16;
    *((_BYTE *)v4 + 33) = 20;
    v5 = *((_DWORD *)v4 + 6);
    HIDWORD(v6) = *((_DWORD *)v4 + 5);
    LODWORD(v6) = HIDWORD(v6);
    v7 = *((_DWORD *)v4 + 7);
    *((_DWORD *)v4 + 5) = v6 >> 16;
    *((_DWORD *)v4 + 6) = v7;
    *((_DWORD *)v4 + 7) = bswap32(bswap32(v5) + 1);
    *((_WORD *)v4 + 18) = 0;
    *((_WORD *)v4 + 5) = 0;
    *((_WORD *)v4 + 5) = sub_1000210C0(v4, *(_BYTE *)v4 & 0xF);
    *((_WORD *)v4 + 18) = sub_100021108(v4);
    v8 = 2;
  }
  else
  {
    objc_msgSend(v3, "setLength:", 60);
    v9 = objc_msgSend(objc_retainAutorelease(v3), "mutableBytes");
    *((_WORD *)v9 + 2) = 5120;
    *((_BYTE *)v9 + 53) = 20;
    v10 = *((_DWORD *)v9 + 11);
    HIDWORD(v11) = *((_DWORD *)v9 + 10);
    LODWORD(v11) = HIDWORD(v11);
    v12 = *((_DWORD *)v9 + 12);
    *((_DWORD *)v9 + 10) = v11 >> 16;
    *((_DWORD *)v9 + 11) = v12;
    *((_DWORD *)v9 + 12) = bswap32(bswap32(v10) + 1);
    *((_WORD *)v9 + 28) = 0;
    *((_WORD *)v9 + 28) = sub_100021188(v9);
    v8 = 30;
  }
  v13 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:protocol:](v13, "writePacket:protocol:", v3, v8);
  objc_release(v3);
  objc_release(v13);
}
