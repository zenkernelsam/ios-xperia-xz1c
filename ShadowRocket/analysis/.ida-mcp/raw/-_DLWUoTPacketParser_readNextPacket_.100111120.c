// -[DLWUoTPacketParser readNextPacket] @ 0x100111120
id __cdecl -[DLWUoTPacketParser readNextPacket](DLWUoTPacketParser *self, SEL a2)
{
  id v3; // x0

  v3 = -[NSMutableArray count](self->packets, "count");
  if ( v3 )
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->packets, "popObject"));
  return objc_autoreleaseReturnValue(v3);
}
