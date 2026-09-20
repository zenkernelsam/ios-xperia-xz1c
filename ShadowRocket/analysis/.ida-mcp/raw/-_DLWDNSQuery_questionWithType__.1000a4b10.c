// -[DLWDNSQuery questionWithType:] @ 0x1000a4b10
id __cdecl -[DLWDNSQuery questionWithType:](DLWDNSQuery *self, SEL a2, int a3)
{
  NSString *v5; // x21
  id v6; // x19
  void *v7; // x22
  void *v8; // x0
  void *v9; // x24
  __int64 v10; // x25
  __int64 v11; // x21
  void *i; // x26
  NSMutableData *v13; // x21
  unsigned int v14; // w0
  id v15; // x22
  void *v16; // x0
  void *v17; // x23
  __int64 v18; // x26
  void *j; // x27
  void *v20; // x24
  __int128 v22; // [xsp+0h] [xbp-1F0h] BYREF
  __int128 v23; // [xsp+10h] [xbp-1E0h]
  __int128 v24; // [xsp+20h] [xbp-1D0h]
  __int128 v25; // [xsp+30h] [xbp-1C0h]
  __int128 v26; // [xsp+40h] [xbp-1B0h] BYREF
  __int128 v27; // [xsp+50h] [xbp-1A0h]
  __int128 v28; // [xsp+60h] [xbp-190h]
  __int128 v29; // [xsp+70h] [xbp-180h]
  __int16 v30; // [xsp+88h] [xbp-168h] BYREF
  unsigned __int8 v31; // [xsp+8Bh] [xbp-165h] BYREF
  __int16 v32; // [xsp+8Ch] [xbp-164h] BYREF
  __int64 v33; // [xsp+8Eh] [xbp-162h]
  __int16 v34; // [xsp+96h] [xbp-15Ah]
  _BYTE v35[128]; // [xsp+98h] [xbp-158h] BYREF
  _BYTE v36[128]; // [xsp+118h] [xbp-D8h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSURL IDNEncodedHostname:](&OBJC_CLASS___NSURL, "IDNEncodedHostname:", v5));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "componentsSeparatedByString:", CFSTR(".")));
  v26 = 0u;
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v26, v36, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v27;
    v11 = 17;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v27 != v10 )
          objc_enumerationMutation(v7);
        v11 += (__int64)objc_msgSend(*(id *)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)i), "length") + 1;
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v26, v36, 16);
    }
    while ( v9 );
  }
  else
  {
    v11 = 17;
  }
  v13 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v11));
  if ( a3 == 28 )
    v14 = -[DLWDNSQuery otherId](self, "otherId");
  else
    v14 = -[DLWDNSQuery queryId](self, "queryId");
  v32 = __rev16(v14);
  v33 = 16777217;
  v34 = 0;
  -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", &v32, 12);
  v24 = 0u;
  v25 = 0u;
  v22 = 0u;
  v23 = 0u;
  v15 = objc_retain(v7);
  v16 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v22, v35, 16);
  if ( v16 )
  {
    v17 = v16;
    v18 = *(_QWORD *)v23;
    do
    {
      for ( j = 0; j != v17; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v23 != v18 )
          objc_enumerationMutation(v15);
        v20 = *(void **)(*((_QWORD *)&v22 + 1) + 8LL * (_QWORD)j);
        v31 = (unsigned __int8)objc_msgSend(v20, "length", (_QWORD)v22);
        -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", &v31, 1);
        -[NSMutableData appendBytes:length:](
          v13,
          "appendBytes:length:",
          objc_msgSend(objc_retainAutorelease(v20), "UTF8String"),
          objc_msgSend(v20, "length"));
      }
      v17 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v22, v35, 16);
    }
    while ( v17 );
  }
  objc_release(v15);
  v31 = 0;
  -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", &v31, 1);
  v30 = bswap32(a3) >> 16;
  -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", &v30, 2);
  v30 = 256;
  -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", &v30, 2);
  objc_release(v15);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v13);
}
