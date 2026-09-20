// -[DLWMkcpCmdOnlySegment serialize:] @ 0x1004517a0
void __cdecl -[DLWMkcpCmdOnlySegment serialize:](DLWMkcpCmdOnlySegment *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // [xsp+8h] [xbp-18h] BYREF
  unsigned __int8 v6; // [xsp+Dh] [xbp-13h] BYREF
  __int16 v7; // [xsp+Eh] [xbp-12h] BYREF

  v4 = objc_retain(a3);
  v7 = __rev16(-[DLWMkcpSegment conv](self, "conv"));
  objc_msgSend(v4, "appendBytes:length:", &v7, 2);
  v6 = -[DLWMkcpSegment command](self, "command");
  objc_msgSend(v4, "appendBytes:length:", &v6, 1);
  v6 = -[DLWMkcpSegment option](self, "option");
  objc_msgSend(v4, "appendBytes:length:", &v6, 1);
  v5 = bswap32(-[DLWMkcpCmdOnlySegment sendingNext](self, "sendingNext"));
  objc_msgSend(v4, "appendBytes:length:", &v5, 4);
  v5 = bswap32(-[DLWMkcpCmdOnlySegment receivingNext](self, "receivingNext"));
  objc_msgSend(v4, "appendBytes:length:", &v5, 4);
  v5 = bswap32(-[DLWMkcpCmdOnlySegment peerRTO](self, "peerRTO"));
  objc_msgSend(v4, "appendBytes:length:", &v5, 4);
  objc_release(v4);
}
