// -[DLWSSHBackend packetParser] @ 0x1001d186c size=0x80
DLWUDPGWPacketParser *__cdecl -[DLWSSHBackend packetParser](DLWSSHBackend *self, SEL a2)
{
  void *v3; // x0
  __int64 v4; // x0
  void *v5; // x8
  DLWServer *v6; // x20

  v3 = *(void **)&self->addrType;
  if ( !v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___DLWUDPGWPacketParser, a2);
    v5 = *(void **)&self->addrType;
    *(_QWORD *)&self->addrType = v4;
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    objc_msgSend(*(id *)&self->addrType, "setType:", -[DLWServer udp](v6, "udp"));
    objc_release(v6);
    v3 = *(void **)&self->addrType;
  }
  return (DLWUDPGWPacketParser *)objc_retainAutoreleaseReturnValue(v3);
}