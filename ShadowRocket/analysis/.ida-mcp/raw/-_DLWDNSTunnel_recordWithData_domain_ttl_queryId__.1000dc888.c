// -[DLWDNSTunnel recordWithData:domain:ttl:queryId:] @ 0x1000dc888 size=0x2a4
id __cdecl -[DLWDNSTunnel recordWithData:domain:ttl:queryId:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        unsigned int a6)
{
  unsigned int v7; // w22
  id v9; // x19
  id v10; // x21
  void *v11; // x20
  char *v12; // x0
  char *v13; // x23
  char *v14; // x8
  int v15; // w9
  char *v16; // x8
  int v17; // t1
  __int16 v18; // w8
  void *v19; // x22
  void *v20; // x23
  void *v21; // x0
  void *v22; // x24
  __int64 v23; // x26
  void *i; // x27
  const char *v25; // x25
  __int16 v27; // [xsp+Eh] [xbp-122h] BYREF
  __int128 v28; // [xsp+10h] [xbp-120h] BYREF
  __int128 v29; // [xsp+20h] [xbp-110h]
  __int128 v30; // [xsp+30h] [xbp-100h]
  __int128 v31; // [xsp+40h] [xbp-F0h]
  __int16 v32; // [xsp+56h] [xbp-DAh] BYREF
  _BYTE v33[128]; // [xsp+58h] [xbp-D8h] BYREF

  v7 = a5;
  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v32 = v7;
  v11 = objc_msgSend(v9, "mutableCopy");
  v12 = (char *)objc_msgSend(objc_retainAutorelease(v11), "mutableBytes");
  v13 = v12;
  if ( !HIWORD(a6) )
    *(_WORD *)v12 = bswap32(a6) >> 16;
  v14 = v12 + 12;
  v15 = (unsigned __int8)v12[12];
  *((_WORD *)v12 + 5) = 0;
  *(_QWORD *)(v12 + 2) = 0x10001008081LL;
  if ( v15 )
  {
    do
    {
      v16 = &v14[v15];
      v17 = (unsigned __int8)v16[1];
      v14 = v16 + 1;
      v15 = v17;
    }
    while ( v17 );
  }
  objc_msgSend(v11, "setLength:", v14 - v12 + 5);
  if ( objc_msgSend(v10, "length") )
  {
    objc_msgSend(v11, "appendBytes:length:", "\xC0\x0C", 2);
    objc_msgSend(v11, "appendBytes:length:", &unk_10055F500, 6);
    v18 = __rev16(v7);
    if ( !v7 )
      v18 = 15360;
    v32 = v18;
    objc_msgSend(v11, "appendBytes:length:", &v32, 2);
    v19 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "componentsSeparatedByString:", CFSTR(".")));
    v28 = 0u;
    v29 = 0u;
    v30 = 0u;
    v31 = 0u;
    v21 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v28, v33, 16);
    if ( v21 )
    {
      v22 = v21;
      v23 = *(_QWORD *)v29;
      do
      {
        for ( i = 0; i != v22; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v29 != v23 )
            objc_enumerationMutation(v20);
          v25 = (const char *)objc_msgSend(
                                objc_retainAutorelease(*(id *)(*((_QWORD *)&v28 + 1) + 8LL * (_QWORD)i)),
                                "UTF8String");
          LOBYTE(v27) = strlen(v25);
          objc_msgSend(v19, "appendBytes:length:", &v27, 1);
          objc_msgSend(v19, "appendBytes:length:", v25, (unsigned __int8)v27);
        }
        v22 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v28, v33, 16);
      }
      while ( v22 );
    }
    objc_msgSend(v19, "appendBytes:length:", &unk_10055F507, 1);
    v27 = bswap32((unsigned int)objc_msgSend(v19, "length")) >> 16;
    objc_msgSend(v11, "appendBytes:length:", &v27, 2);
    objc_msgSend(v11, "appendData:", v19);
    objc_release(v20);
    objc_release(v19);
  }
  else
  {
    v13[7] = 0;
  }
  objc_release(v10);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v11);
}