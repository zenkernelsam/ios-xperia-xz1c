// -[DLWMkcpCmdOnlySegment parse:] @ 0x10045166c
bool __cdecl -[DLWMkcpCmdOnlySegment parse:](DLWMkcpCmdOnlySegment *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  unsigned int v7; // [xsp+8h] [xbp-28h] BYREF
  unsigned __int8 v8; // [xsp+Ch] [xbp-24h] BYREF
  unsigned __int8 v9; // [xsp+Dh] [xbp-23h] BYREF
  unsigned __int16 v10; // [xsp+Eh] [xbp-22h] BYREF

  v4 = objc_retain(a3);
  objc_msgSend(v4, "getBytes:range:", &v10, 0, 2);
  -[DLWMkcpSegment setConv:](self, "setConv:", bswap32(v10) >> 16);
  v9 = 0;
  objc_msgSend(v4, "getBytes:range:", &v9, 2, 1);
  -[DLWMkcpSegment setCommand:](self, "setCommand:", v9);
  objc_msgSend(v4, "getBytes:range:", &v8, 3, 1);
  -[DLWMkcpSegment setOption:](self, "setOption:", v8);
  v5 = objc_msgSend(v4, "length");
  if ( (unsigned __int64)v5 >= 0x10 )
  {
    objc_msgSend(v4, "getBytes:range:", &v7, 4, 4);
    -[DLWMkcpCmdOnlySegment setSendingNext:](self, "setSendingNext:", bswap32(v7));
    objc_msgSend(v4, "getBytes:range:", &v7, 8, 4);
    -[DLWMkcpCmdOnlySegment setReceivingNext:](self, "setReceivingNext:", bswap32(v7));
    objc_msgSend(v4, "getBytes:range:", &v7, 12, 4);
    -[DLWMkcpCmdOnlySegment setPeerRTO:](self, "setPeerRTO:", bswap32(v7));
  }
  objc_release(v4);
  return (unsigned __int64)v5 > 0xF;
}
