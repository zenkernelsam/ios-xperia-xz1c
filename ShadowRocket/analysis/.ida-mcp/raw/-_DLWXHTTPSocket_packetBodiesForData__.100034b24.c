// -[DLWXHTTPSocket packetBodiesForData:] @ 0x100034b24
id __cdecl -[DLWXHTTPSocket packetBodiesForData:](DLWXHTTPSocket *self, SEL a2, id a3)
{
  NSData *v4; // x19
  DLWXHTTPConfig *v5; // x20
  NSUInteger v6; // x22
  NSData *v7; // x20
  unsigned __int64 v8; // x22
  DLWXHTTPConfig *v9; // x23
  DLWXHTTPRangeConfig *v10; // x24
  unsigned int v11; // w25
  unsigned __int64 v12; // x23
  char *v13; // x0
  NSData *v14; // x24
  NSArray *v15; // x0
  NSArray *v16; // x21
  NSData *v18; // [xsp+8h] [xbp-68h] BYREF
  NSData *v19; // [xsp+10h] [xbp-60h] BYREF

  v4 = (NSData *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  if ( -[DLWXHTTPConfig isPacketUp](v5, "isPacketUp") )
  {
    v6 = -[NSData length](v4, "length");
    objc_release(v5);
    if ( v6 )
    {
      v7 = 0;
      if ( -[NSData length](v4, "length") )
      {
        v8 = 0;
        while ( 1 )
        {
          v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
          v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig scMaxEachPostBytes](v9, "scMaxEachPostBytes"));
          v11 = -[DLWXHTTPRangeConfig rand](v10, "rand");
          objc_release(v10);
          objc_release(v9);
          if ( v11 )
            v12 = v11;
          else
            v12 = 1000000;
          v13 = -[NSData length](v4, "length");
          if ( (unsigned __int64)&v13[-v8] < v12 )
            v12 = (unsigned __int64)&v13[-v8];
          if ( !v8 && -[NSData length](v4, "length") == v12 )
            break;
          if ( !v7 )
            v7 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
          v14 = objc_retainAutoreleasedReturnValue(-[NSData subdataWithRange:](v4, "subdataWithRange:", v8, v12));
          -[NSData addObject:](v7, "addObject:", v14);
          objc_release(v14);
          v8 += v12;
          if ( v8 >= -[NSData length](v4, "length") )
            goto LABEL_15;
        }
        v18 = v4;
        v15 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v18, 1));
      }
      else
      {
LABEL_15:
        v15 = objc_retain(v7);
        v7 = (NSData *)v15;
      }
      v16 = v15;
      goto LABEL_21;
    }
  }
  else
  {
    objc_release(v5);
  }
  v7 = v4;
  if ( !v4 )
    v7 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
  v19 = v7;
  v16 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v19, 1));
  if ( !v4 )
LABEL_21:
    objc_release(v7);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v16);
}
