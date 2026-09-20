// -[DLWMkcpAckSegment serialize:] @ 0x1004513a0
void __cdecl -[DLWMkcpAckSegment serialize:](DLWMkcpAckSegment *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  unsigned int v6; // w22
  NSMutableArray *v7; // x20
  void *v8; // x0
  void *v9; // x21
  __int64 v10; // x22
  void *v11; // x23
  unsigned int v12; // [xsp+Ch] [xbp-114h] BYREF
  __int128 v13; // [xsp+10h] [xbp-110h] BYREF
  __int128 v14; // [xsp+20h] [xbp-100h]
  __int128 v15; // [xsp+30h] [xbp-F0h]
  __int128 v16; // [xsp+40h] [xbp-E0h]
  unsigned int v17; // [xsp+5Ch] [xbp-C4h] BYREF
  unsigned int v18; // [xsp+60h] [xbp-C0h] BYREF
  unsigned __int8 v19; // [xsp+65h] [xbp-BBh] BYREF
  __int16 v20; // [xsp+66h] [xbp-BAh] BYREF
  _BYTE v21[128]; // [xsp+68h] [xbp-B8h] BYREF

  v4 = objc_retain(a3);
  v20 = __rev16(-[DLWMkcpSegment conv](self, "conv"));
  objc_msgSend(v4, "appendBytes:length:", &v20, 2);
  v19 = 0;
  objc_msgSend(v4, "appendBytes:length:", &v19, 1);
  v19 = -[DLWMkcpSegment option](self, "option");
  objc_msgSend(v4, "appendBytes:length:", &v19, 1);
  v18 = bswap32(-[DLWMkcpAckSegment receivingWindow](self, "receivingWindow"));
  objc_msgSend(v4, "appendBytes:length:", &v18, 4);
  v18 = bswap32(-[DLWMkcpAckSegment receivingNext](self, "receivingNext"));
  objc_msgSend(v4, "appendBytes:length:", &v18, 4);
  v18 = bswap32(-[DLWMkcpAckSegment timestamp](self, "timestamp"));
  objc_msgSend(v4, "appendBytes:length:", &v18, 4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckSegment numberList](self, "numberList"));
  v6 = (unsigned int)-[NSMutableArray count](v5, "count");
  objc_release(v5);
  v17 = v6;
  objc_msgSend(v4, "appendBytes:length:", &v17, 1);
  v15 = 0u;
  v16 = 0u;
  v13 = 0u;
  v14 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckSegment numberList](self, "numberList"));
  v8 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v7,
         "countByEnumeratingWithState:objects:count:",
         &v13,
         v21,
         16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v14;
    do
    {
      v11 = 0;
      do
      {
        if ( *(_QWORD *)v14 != v10 )
          objc_enumerationMutation(v7);
        v12 = bswap32((unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)v11), "unsignedIntValue"));
        objc_msgSend(v4, "appendBytes:length:", &v12, 4);
        v11 = (char *)v11 + 1;
      }
      while ( v9 != v11 );
      v9 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v7,
             "countByEnumeratingWithState:objects:count:",
             &v13,
             v21,
             16);
    }
    while ( v9 );
  }
  objc_release(v7);
  objc_release(v4);
}
