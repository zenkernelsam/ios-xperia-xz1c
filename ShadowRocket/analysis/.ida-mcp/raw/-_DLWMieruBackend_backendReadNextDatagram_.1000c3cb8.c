// -[DLWMieruBackend backendReadNextDatagram] @ 0x1000c3cb8 size=0x1ac
id __cdecl -[DLWMieruBackend backendReadNextDatagram](DLWMieruBackend *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  NSData *v5; // x21
  NSMutableData *v6; // x20
  char *v7; // x21
  NSMutableData *v8; // x19
  unsigned __int64 v10; // x24
  NSMutableData *v11; // x22
  NSUInteger v12; // x23
  int v13; // w9
  unsigned __int64 v14; // x9

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
  v4 = -[NSMutableData length](v3, "length");
  objc_release(v3);
  if ( v4 < 4 )
    goto LABEL_2;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
  v7 = (char *)-[NSMutableData bytes](objc_retainAutorelease(v6), "bytes");
  objc_release(v6);
  if ( *v7 )
    goto LABEL_4;
  v10 = bswap32(*(unsigned __int16 *)(v7 + 1)) >> 16;
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
  v12 = -[NSMutableData length](v11, "length");
  objc_release(v11);
  if ( v12 >= v10 + 4 )
  {
    if ( (unsigned __int8)v7[v10 + 3] != 255 || (unsigned int)v10 < 6 || v7[3] || v7[4] || v7[5] )
      goto LABEL_4;
    v13 = (unsigned __int8)v7[6];
    switch ( v13 )
    {
      case 1:
        v14 = 10;
        break;
      case 3:
        v14 = (unsigned __int8)v7[7] + 7LL;
        break;
      case 4:
        v14 = 22;
        break;
      default:
        goto LABEL_4;
    }
    if ( v10 >= v14 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v7[v14 + 3], v10 - v14));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        v8,
        "replaceBytesInRange:withBytes:length:",
        0,
        v10 + 4,
        0,
        0);
      goto LABEL_5;
    }
LABEL_4:
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
    -[NSMutableData setLength:](v8, "setLength:", 0);
    v5 = 0;
LABEL_5:
    objc_release(v8);
    return objc_autoreleaseReturnValue(v5);
  }
LABEL_2:
  v5 = 0;
  return objc_autoreleaseReturnValue(v5);
}