// -[DLWUDPGWPacketParser readNextPacket] @ 0x1001d08e0
id __cdecl -[DLWUDPGWPacketParser readNextPacket](DLWUDPGWPacketParser *self, SEL a2)
{
  id v3; // x0

  v3 = -[NSMutableArray count](self->packets, "count");
  if ( v3 )
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->packets, "popObject"));
  return objc_autoreleaseReturnValue(v3);
}
