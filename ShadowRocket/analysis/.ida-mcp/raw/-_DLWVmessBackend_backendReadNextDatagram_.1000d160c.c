// -[DLWVmessBackend backendReadNextDatagram] @ 0x1000d160c size=0x44
id __cdecl -[DLWVmessBackend backendReadNextDatagram](DLWVmessBackend *self, SEL a2)
{
  DLWXUDPPacketParser *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend packetParser](self, "packetParser"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWXUDPPacketParser readNextPacket](v2, "readNextPacket"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}