// +[DLWDNSRecord DNSRequest:IPv6:] @ 0x1000a7078
id __cdecl +[DLWDNSRecord DNSRequest:IPv6:](id a1, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  id v5; // x19
  NSMutableData *v6; // x20
  char *v7; // x22
  void *v8; // x22
  void *v9; // x0
  void *v10; // x23
  __int64 v11; // x26
  void *i; // x27
  void *v13; // x24
  __int16 v14; // w8
  __int16 v16; // [xsp+Eh] [xbp-122h] BYREF
  __int128 v17; // [xsp+10h] [xbp-120h] BYREF
  __int128 v18; // [xsp+20h] [xbp-110h]
  __int128 v19; // [xsp+30h] [xbp-100h]
  __int128 v20; // [xsp+40h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+58h] [xbp-D8h] BYREF

  v4 = a4;
  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 12));
  v7 = -[NSMutableData mutableBytes](objc_retainAutorelease(v6), "mutableBytes");
  *(_WORD *)v7 = bswap32(arc4random()) >> 16;
  *(_QWORD *)(v7 + 2) = 16777217;
  *((_WORD *)v7 + 5) = 0;
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "componentsSeparatedByString:", CFSTR(".")));
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
  if ( v9 )
  {
    v10 = v9;
    v11 = *(_QWORD *)v18;
    do
    {
      for ( i = 0; i != v10; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v18 != v11 )
          objc_enumerationMutation(v8);
        v13 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)i);
        LOBYTE(v16) = (unsigned __int8)objc_msgSend(v13, "length");
        -[NSMutableData appendBytes:length:](v6, "appendBytes:length:", &v16, 1);
        -[NSMutableData appendBytes:length:](
          v6,
          "appendBytes:length:",
          objc_msgSend(objc_retainAutorelease(v13), "UTF8String"),
          objc_msgSend(v13, "length"));
      }
      v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    }
    while ( v10 );
  }
  -[NSMutableData appendBytes:length:](v6, "appendBytes:length:", &unk_10055F43C, 1);
  if ( v4 )
    v14 = 7168;
  else
    v14 = 256;
  v16 = v14;
  -[NSMutableData appendBytes:length:](v6, "appendBytes:length:", &v16, 2);
  v16 = 256;
  -[NSMutableData appendBytes:length:](v6, "appendBytes:length:", &v16, 2);
  objc_release(v8);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
