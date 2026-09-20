// -[DLWMkcpDataSegment parse:] @ 0x100450ba8
bool __cdecl -[DLWMkcpDataSegment parse:](DLWMkcpDataSegment *self, SEL a2, id a3)
{
  id v4; // x19
  bool v5; // w21
  unsigned __int64 v6; // x22
  char *v7; // x8
  void *v8; // x22
  unsigned int v10; // [xsp+8h] [xbp-28h] BYREF
  unsigned __int8 v11; // [xsp+Ch] [xbp-24h] BYREF
  char v12; // [xsp+Dh] [xbp-23h] BYREF
  unsigned __int16 v13; // [xsp+Eh] [xbp-22h] BYREF

  v4 = objc_retain(a3);
  objc_msgSend(v4, "getBytes:range:", &v13, 0, 2);
  -[DLWMkcpSegment setConv:](self, "setConv:", bswap32(v13) >> 16);
  -[DLWMkcpSegment setCommand:](self, "setCommand:", 1);
  v12 = 0;
  objc_msgSend(v4, "getBytes:range:", &v12, 2, 1);
  objc_msgSend(v4, "getBytes:range:", &v11, 3, 1);
  -[DLWMkcpSegment setOption:](self, "setOption:", v11);
  v5 = 0;
  if ( (unsigned __int64)objc_msgSend(v4, "length") >= 0xF )
  {
    objc_msgSend(v4, "getBytes:range:", &v10, 4, 4);
    -[DLWMkcpDataSegment setTimestamp:](self, "setTimestamp:", bswap32(v10));
    objc_msgSend(v4, "getBytes:range:", &v10, 8, 4);
    -[DLWMkcpDataSegment setNumber:](self, "setNumber:", bswap32(v10));
    objc_msgSend(v4, "getBytes:range:", &v10, 12, 4);
    -[DLWMkcpDataSegment setSendingNext:](self, "setSendingNext:", bswap32(v10));
    objc_msgSend(v4, "getBytes:range:", &v13, 16, 2);
    v6 = bswap32(v13) >> 16;
    v7 = (char *)objc_msgSend(v4, "length") - 18;
    v5 = (unsigned __int64)v7 >= v6;
    if ( (unsigned __int64)v7 >= v6 )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "subdataWithRange:", 18, v6));
      -[DLWMkcpDataSegment setPayload:](self, "setPayload:", v8);
      objc_release(v8);
    }
  }
  objc_release(v4);
  return v5;
}
