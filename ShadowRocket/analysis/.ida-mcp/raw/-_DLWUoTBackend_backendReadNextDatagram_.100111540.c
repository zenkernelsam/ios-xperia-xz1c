// -[DLWUoTBackend backendReadNextDatagram] @ 0x100111540 size=0x44
id __cdecl -[DLWUoTBackend backendReadNextDatagram](DLWUoTBackend *self, SEL a2)
{
  DLWUoTPacketParser *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWUoTBackend packetParser](self, "packetParser"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWUoTPacketParser readNextPacket](v2, "readNextPacket"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}