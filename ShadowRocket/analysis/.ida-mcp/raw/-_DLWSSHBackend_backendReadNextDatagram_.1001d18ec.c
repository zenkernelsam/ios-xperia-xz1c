// -[DLWSSHBackend backendReadNextDatagram] @ 0x1001d18ec size=0x44
id __cdecl -[DLWSSHBackend backendReadNextDatagram](DLWSSHBackend *self, SEL a2)
{
  DLWUDPGWPacketParser *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWSSHBackend packetParser](self, "packetParser"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWUDPGWPacketParser readNextPacket](v2, "readNextPacket"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}