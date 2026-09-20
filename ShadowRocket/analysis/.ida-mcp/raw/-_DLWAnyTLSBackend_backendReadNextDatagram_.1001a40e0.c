// -[DLWAnyTLSBackend backendReadNextDatagram] @ 0x1001a40e0 size=0x44
id __cdecl -[DLWAnyTLSBackend backendReadNextDatagram](DLWAnyTLSBackend *self, SEL a2)
{
  DLWAnyTLSPacketParser *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSBackend packetParser](self, "packetParser"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPacketParser readNextPacket](v2, "readNextPacket"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}