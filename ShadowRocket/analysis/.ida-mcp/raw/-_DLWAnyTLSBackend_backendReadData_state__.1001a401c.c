// -[DLWAnyTLSBackend backendReadData:state:] @ 0x1001a401c size=0xc4
id __cdecl -[DLWAnyTLSBackend backendReadData:state:](DLWAnyTLSBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  DLWAnyTLSPacketParser *v7; // x21
  DLWAnyTLSPacketParser *v8; // x20
  id v9; // x21

  v6 = objc_retain(a3);
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
  *a4 = 0;
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSBackend packetParser](self, "packetParser"));
    -[DLWAnyTLSPacketParser parseWithData:](v7, "parseWithData:", v6);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSBackend packetParser](self, "packetParser"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPacketParser readNextPacket](v8, "readNextPacket"));
    objc_release(v6);
    objc_release(v8);
    v6 = v9;
  }
  objc_release(objc_retainAutoreleaseReturnValue(v6));
  return v6;
}