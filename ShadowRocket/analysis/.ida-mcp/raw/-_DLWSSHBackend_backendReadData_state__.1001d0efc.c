// -[DLWSSHBackend backendReadData:state:] @ 0x1001d0efc size=0x264
id __cdecl -[DLWSSHBackend backendReadData:state:](DLWSSHBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  DLWUDPGWPacketParser *v6; // x0
  DLWUDPGWPacketParser *v7; // x19
  unsigned int flags; // w8
  DLWServer *v9; // x22
  unsigned int v10; // w23
  DLWBackendDelegate *v11; // x21
  id v12; // x20
  DLWUDPGWPacketParser *v13; // x23
  DLWUDPGWPacketParser *v14; // x21
  DLWUDPGWPacketParser *v15; // x20
  DLWUDPGWPacketParser *v16; // x22
  DLWUDPGWPacketParser *v17; // x23
  DLWUDPGWPacketParser *v18; // x22
  signed __int64 v19; // x8
  signed __int64 v20; // x8

  v6 = (DLWUDPGWPacketParser *)objc_retain(a3);
  v7 = v6;
  *a4 = 0;
  flags = self->flags;
  if ( (flags & 2) != 0 )
  {
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWSSHBackend packetParser](self, "packetParser"));
      -[DLWUDPGWPacketParser parseWithData:](v14, "parseWithData:", v7);
      objc_release(v14);
      v15 = objc_retainAutoreleasedReturnValue(-[DLWSSHBackend packetParser](self, "packetParser"));
      v13 = (DLWUDPGWPacketParser *)objc_retainAutoreleasedReturnValue(-[DLWUDPGWPacketParser readNextPacket](v15, "readNextPacket"));
      objc_release(v7);
      v7 = v15;
      goto LABEL_19;
    }
  }
  else
  {
    if ( (flags & 4) == 0 )
    {
      if ( *(_BYTE *)-[DLWUDPGWPacketParser bytes](objc_retainAutorelease(v6), "bytes") == 1 )
      {
        if ( -[DLWBackend isDatagram](self, "isDatagram") )
        {
          if ( self->addr.var0.dst6.__u6_addr8[14] == 3 )
          {
            v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v10 = -[DLWServer udp](v9, "udp");
            objc_release(v9);
            if ( v10 == 1 )
            {
              self->flags |= 4u;
              v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
              v12 = objc_retainAutoreleasedReturnValue(-[DLWSSHBackend buildDNSData](self, "buildDNSData"));
              -[DLWBackendDelegate writeProxyWithData:startWriting:](v11, "writeProxyWithData:startWriting:", v12, 1);
              objc_release(v12);
              objc_release(v11);
              v13 = 0;
LABEL_19:
              objc_release(v7);
              v7 = v13;
              return objc_autoreleaseReturnValue(v7);
            }
          }
        }
        v13 = 0;
        self->flags |= 2u;
        v20 = 4;
      }
      else
      {
        v13 = 0;
        v20 = 2;
      }
      *a4 = v20;
      goto LABEL_19;
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWSSHBackend packetParser](self, "packetParser"));
    -[DLWUDPGWPacketParser parseWithData:](v16, "parseWithData:", v7);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWSSHBackend packetParser](self, "packetParser"));
    v18 = (DLWUDPGWPacketParser *)objc_retainAutoreleasedReturnValue(-[DLWUDPGWPacketParser readNextPacket](v17, "readNextPacket"));
    objc_release(v7);
    objc_release(v17);
    if ( v18 )
    {
      if ( -[DLWSSHBackend parseDnsResponse:length:](
             self,
             "parseDnsResponse:length:",
             -[DLWUDPGWPacketParser bytes](objc_retainAutorelease(v18), "bytes"),
             -[DLWUDPGWPacketParser length](v18, "length")) )
      {
        self->flags |= 2u;
        v19 = 4;
      }
      else
      {
        v19 = 2;
      }
      v13 = 0;
      *a4 = v19;
      v7 = v18;
      goto LABEL_19;
    }
    v7 = 0;
  }
  return objc_autoreleaseReturnValue(v7);
}