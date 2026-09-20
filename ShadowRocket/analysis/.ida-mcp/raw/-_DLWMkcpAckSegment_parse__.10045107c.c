// -[DLWMkcpAckSegment parse:] @ 0x10045107c
bool __cdecl -[DLWMkcpAckSegment parse:](DLWMkcpAckSegment *self, SEL a2, id a3)
{
  id v4; // x19
  bool v5; // w21
  void *v6; // x0
  unsigned __int64 v7; // x9
  int v8; // w25
  __int64 v9; // x22
  NSMutableArray *v10; // x23
  NSNumber *v11; // x24
  int v13; // [xsp+4h] [xbp-4Ch] BYREF
  unsigned int v14; // [xsp+8h] [xbp-48h] BYREF
  unsigned __int8 v15; // [xsp+Ch] [xbp-44h] BYREF
  char v16; // [xsp+Dh] [xbp-43h] BYREF
  unsigned __int16 v17; // [xsp+Eh] [xbp-42h] BYREF

  v4 = objc_retain(a3);
  objc_msgSend(v4, "getBytes:range:", &v17, 0, 2);
  -[DLWMkcpSegment setConv:](self, "setConv:", bswap32(v17) >> 16);
  -[DLWMkcpSegment setCommand:](self, "setCommand:", 0);
  v16 = 0;
  objc_msgSend(v4, "getBytes:range:", &v16, 2, 1);
  objc_msgSend(v4, "getBytes:range:", &v15, 3, 1);
  -[DLWMkcpSegment setOption:](self, "setOption:", v15);
  v5 = 0;
  if ( (unsigned __int64)objc_msgSend(v4, "length") >= 0x11 )
  {
    objc_msgSend(v4, "getBytes:range:", &v14, 4, 4);
    -[DLWMkcpAckSegment setReceivingWindow:](self, "setReceivingWindow:", bswap32(v14));
    objc_msgSend(v4, "getBytes:range:", &v14, 8, 4);
    -[DLWMkcpAckSegment setReceivingNext:](self, "setReceivingNext:", bswap32(v14));
    objc_msgSend(v4, "getBytes:range:", &v14, 12, 4);
    -[DLWMkcpAckSegment setTimestamp:](self, "setTimestamp:", bswap32(v14));
    v13 = 0;
    objc_msgSend(v4, "getBytes:range:", &v13, 16, 1);
    v6 = objc_msgSend(v4, "length");
    v7 = 4LL * v13 + 17;
    v5 = (unsigned __int64)v6 >= v7;
    if ( (unsigned __int64)v6 >= v7 && v13 >= 1 )
    {
      v8 = 0;
      v9 = 17;
      do
      {
        objc_msgSend(v4, "getBytes:range:", &v14, v9, 4);
        v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckSegment numberList](self, "numberList"));
        v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", bswap32(v14)));
        -[NSMutableArray addObject:](v10, "addObject:", v11);
        objc_release(v11);
        objc_release(v10);
        v9 += 4;
        ++v8;
      }
      while ( v8 < v13 );
    }
  }
  objc_release(v4);
  return v5;
}
