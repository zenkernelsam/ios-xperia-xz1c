// -[DLWDNSTunnel writeEmptyPacket:] @ 0x1000e21f0 size=0x98
void __cdecl -[DLWDNSTunnel writeEmptyPacket:](DLWDNSTunnel *self, SEL a2, id a3)
{
  id v4; // x21
  NSMutableData *v5; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSMutableData dataWithBytes:length:](
           &OBJC_CLASS___NSMutableData,
           "dataWithBytes:length:",
           objc_msgSend(v4, "udpPayloadBytes"),
           objc_msgSend(v4, "udpPayloadLength")));
  -[NSMutableData replaceBytesInRange:withBytes:length:](
    v5,
    "replaceBytesInRange:withBytes:length:",
    2,
    2,
    "\x81\x83",
    2);
  -[DLWDNSTunnel writePacket:answer:](self, "writePacket:answer:", v4, v5);
  objc_release(v4);
  objc_release(v5);
}