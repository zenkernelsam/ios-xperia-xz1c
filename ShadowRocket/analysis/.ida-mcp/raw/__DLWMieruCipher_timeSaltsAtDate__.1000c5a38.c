// +[DLWMieruCipher timeSaltsAtDate:] @ 0x1000c5a38
id __cdecl +[DLWMieruCipher timeSaltsAtDate:](id a1, SEL a2, id a3)
{
  double v3; // d0
  unsigned __int64 v4; // x19
  NSNumber *v5; // x20
  NSNumber *v6; // x21
  NSNumber *v7; // x19
  NSArray *v8; // x22
  NSMutableArray *v9; // x19
  NSArray *v10; // x20
  void *v11; // x0
  void *v12; // x21
  __int64 v13; // x23
  void *v14; // x25
  NSData *v15; // x22
  unsigned __int64 data; // [xsp+8h] [xbp-148h] BYREF
  __int128 v18; // [xsp+10h] [xbp-140h] BYREF
  __int128 v19; // [xsp+20h] [xbp-130h]
  __int128 v20; // [xsp+30h] [xbp-120h]
  __int128 v21; // [xsp+40h] [xbp-110h]
  unsigned __int8 md[32]; // [xsp+50h] [xbp-100h] BYREF
  _BYTE v23[128]; // [xsp+70h] [xbp-E0h] BYREF
  _QWORD v24[3]; // [xsp+F0h] [xbp-60h] BYREF

  objc_msgSend(a3, "timeIntervalSince1970");
  v4 = 120 * llround(v3 / 120.0);
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v4 - 120));
  v24[0] = v5;
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v4));
  v24[1] = v6;
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v4 + 120));
  v24[2] = v7;
  v8 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v24, 3));
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSMutableArray arrayWithCapacity:](
           &OBJC_CLASS___NSMutableArray,
           "arrayWithCapacity:",
           -[NSArray count](v8, "count")));
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v10 = objc_retain(v8);
  v11 = -[NSArray countByEnumeratingWithState:objects:count:](
          v10,
          "countByEnumeratingWithState:objects:count:",
          &v18,
          v23,
          16);
  if ( v11 )
  {
    v12 = v11;
    v13 = *(_QWORD *)v19;
    do
    {
      v14 = 0;
      do
      {
        if ( *(_QWORD *)v19 != v13 )
          objc_enumerationMutation(v10);
        data = bswap64((unsigned __int64)objc_msgSend(
                                           *(id *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v14),
                                           "unsignedLongLongValue"));
        CC_SHA256(&data, 8u, md);
        v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", md, 32));
        -[NSMutableArray addObject:](v9, "addObject:", v15);
        objc_release(v15);
        v14 = (char *)v14 + 1;
      }
      while ( v12 != v14 );
      v12 = -[NSArray countByEnumeratingWithState:objects:count:](
              v10,
              "countByEnumeratingWithState:objects:count:",
              &v18,
              v23,
              16);
    }
    while ( v12 );
  }
  objc_release(v10);
  objc_release(v10);
  return objc_autoreleaseReturnValue(v9);
}
