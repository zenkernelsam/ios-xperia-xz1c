// -[DLWSSHBackend buildDNSData] @ 0x1001d1564 size=0x308
id __cdecl -[DLWSSHBackend buildDNSData](DLWSSHBackend *self, SEL a2)
{
  NSString *v3; // x20
  id v4; // x19
  void *v5; // x22
  void *v6; // x0
  void *v7; // x20
  __int64 v8; // x24
  __int64 v9; // x23
  void *i; // x25
  NSMutableData *v11; // x20
  id v12; // x21
  void *v13; // x0
  void *v14; // x22
  __int64 v15; // x25
  void *j; // x26
  void *v17; // x23
  __int128 v19; // [xsp+0h] [xbp-200h] BYREF
  __int128 v20; // [xsp+10h] [xbp-1F0h]
  __int128 v21; // [xsp+20h] [xbp-1E0h]
  __int128 v22; // [xsp+30h] [xbp-1D0h]
  __int16 v23; // [xsp+44h] [xbp-1BCh] BYREF
  char v24; // [xsp+46h] [xbp-1BAh]
  __int16 v25; // [xsp+47h] [xbp-1B9h]
  in_addr_t v26; // [xsp+49h] [xbp-1B7h]
  __int16 v27; // [xsp+4Dh] [xbp-1B3h]
  __int128 v28; // [xsp+50h] [xbp-1B0h] BYREF
  __int128 v29; // [xsp+60h] [xbp-1A0h]
  __int128 v30; // [xsp+70h] [xbp-190h]
  __int128 v31; // [xsp+80h] [xbp-180h]
  __int16 v32; // [xsp+98h] [xbp-168h] BYREF
  unsigned __int8 v33; // [xsp+9Bh] [xbp-165h] BYREF
  __int16 v34; // [xsp+9Ch] [xbp-164h] BYREF
  __int64 v35; // [xsp+9Eh] [xbp-162h]
  __int16 v36; // [xsp+A6h] [xbp-15Ah]
  _BYTE v37[128]; // [xsp+A8h] [xbp-158h] BYREF
  _BYTE v38[128]; // [xsp+128h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  v4 = objc_retainAutoreleasedReturnValue(+[NSURL IDNEncodedHostname:](&OBJC_CLASS___NSURL, "IDNEncodedHostname:", v3));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR(".")));
  v28 = 0u;
  v29 = 0u;
  v30 = 0u;
  v31 = 0u;
  v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v28, v38, 16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v29;
    v9 = 28;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v29 != v8 )
          objc_enumerationMutation(v5);
        v9 += (__int64)objc_msgSend(*(id *)(*((_QWORD *)&v28 + 1) + 8LL * (_QWORD)i), "length") + 1;
      }
      v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v28, v38, 16);
    }
    while ( v7 );
  }
  else
  {
    v9 = 28;
  }
  v11 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v9));
  v23 = v9 - 2;
  v24 = 4;
  v25 = 0;
  v26 = inet_addr("8.8.8.8");
  v27 = 13568;
  -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", &v23, 11);
  v34 = bswap32(self->connId) >> 16;
  v35 = 16777217;
  v36 = 0;
  -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", &v34, 12);
  v21 = 0u;
  v22 = 0u;
  v19 = 0u;
  v20 = 0u;
  v12 = objc_retain(v5);
  v13 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v19, v37, 16);
  if ( v13 )
  {
    v14 = v13;
    v15 = *(_QWORD *)v20;
    do
    {
      for ( j = 0; j != v14; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v20 != v15 )
          objc_enumerationMutation(v12);
        v17 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)j);
        v33 = (unsigned __int8)objc_msgSend(v17, "length", (_QWORD)v19);
        -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", &v33, 1);
        -[NSMutableData appendBytes:length:](
          v11,
          "appendBytes:length:",
          objc_msgSend(objc_retainAutorelease(v17), "UTF8String"),
          objc_msgSend(v17, "length"));
      }
      v14 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v19, v37, 16);
    }
    while ( v14 );
  }
  objc_release(v12);
  v33 = 0;
  -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", &v33, 1);
  v32 = 256;
  -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", &v32, 2);
  v32 = 256;
  -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", &v32, 2);
  objc_release(v12);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v11);
}