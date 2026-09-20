// -[DLWDNSTunnel replacePacket:withDomain:] @ 0x1000e2310 size=0x20c
id __cdecl -[DLWDNSTunnel replacePacket:withDomain:](DLWDNSTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  char *v7; // x21
  char *v8; // x22
  __int64 v9; // x10
  char *v10; // x8
  __int64 v11; // x27
  __int64 v12; // x10
  bool v13; // zf
  NSMutableData *v15; // x23
  void *v16; // x24
  void *v17; // x0
  void *v18; // x25
  __int64 v19; // x28
  void *i; // x19
  void *v21; // x26
  void *v22; // x0
  id v24; // [xsp+0h] [xbp-130h]
  unsigned __int8 v25; // [xsp+Fh] [xbp-121h] BYREF
  __int128 v26; // [xsp+10h] [xbp-120h] BYREF
  __int128 v27; // [xsp+20h] [xbp-110h]
  __int128 v28; // [xsp+30h] [xbp-100h]
  __int128 v29; // [xsp+40h] [xbp-F0h]
  _BYTE v30[128]; // [xsp+50h] [xbp-E0h] BYREF

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = (char *)objc_msgSend(v5, "udpPayloadLength");
  v24 = v5;
  v8 = (char *)objc_msgSend(v5, "udpPayloadBytes");
  v9 = 0;
  v10 = v8 + 12;
  do
  {
    v11 = v9;
    v12 = (unsigned __int8)*v10;
    v13 = v12 == 0;
    v10 += v12 + 1;
    v9 = v11 + v12 + 1;
  }
  while ( !v13 && v10 < &v7[(_QWORD)v8] );
  v15 = objc_retainAutoreleasedReturnValue(
          +[NSMutableData dataWithCapacity:](
            &OBJC_CLASS___NSMutableData,
            "dataWithCapacity:",
            &v7[(_QWORD)objc_msgSend(v6, "length") - v11]));
  -[NSMutableData appendBytes:length:](v15, "appendBytes:length:", v8, 12);
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "componentsSeparatedByString:", CFSTR(".")));
  v26 = 0u;
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  v17 = objc_msgSend(v16, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
  if ( v17 )
  {
    v18 = v17;
    v19 = *(_QWORD *)v27;
    do
    {
      for ( i = 0; i != v18; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v27 != v19 )
          objc_enumerationMutation(v16);
        v21 = *(void **)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)i);
        v25 = (unsigned __int8)objc_msgSend(v21, "lengthOfBytesUsingEncoding:", 4);
        -[NSMutableData appendBytes:length:](v15, "appendBytes:length:", &v25, 1);
        v22 = objc_msgSend(objc_retainAutorelease(v21), "UTF8String");
        -[NSMutableData appendBytes:length:](v15, "appendBytes:length:", v22, v25);
      }
      v18 = objc_msgSend(v16, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
    }
    while ( v18 );
  }
  -[NSMutableData appendBytes:length:](v15, "appendBytes:length:", &v8[v11 + 12], &v7[-v11 - 12]);
  objc_release(v16);
  objc_release(v6);
  objc_release(v24);
  return objc_autoreleaseReturnValue(v15);
}