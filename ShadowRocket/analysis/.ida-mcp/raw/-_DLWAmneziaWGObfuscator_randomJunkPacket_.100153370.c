// -[DLWAmneziaWGObfuscator randomJunkPacket] @ 0x100153370
id __cdecl -[DLWAmneziaWGObfuscator randomJunkPacket](DLWAmneziaWGObfuscator *self, SEL a2)
{
  size_t v2; // x19
  NSMutableData *v3; // x20

  v2 = arc4random_uniform(self->junkPacketMaxSize - self->junkPacketMinSize) + self->junkPacketMinSize;
  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v2));
  arc4random_buf(-[NSMutableData mutableBytes](objc_retainAutorelease(v3), "mutableBytes"), v2);
  return objc_autoreleaseReturnValue(v3);
}
