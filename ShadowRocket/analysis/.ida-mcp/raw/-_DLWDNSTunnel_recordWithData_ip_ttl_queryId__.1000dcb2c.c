// -[DLWDNSTunnel recordWithData:ip:ttl:queryId:] @ 0x1000dcb2c size=0x2fc
id __cdecl -[DLWDNSTunnel recordWithData:ip:ttl:queryId:](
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
  char *v12; // x24
  unsigned int v13; // w23
  char *v14; // x8
  int v15; // w9
  char *v16; // x8
  int v17; // t1
  __int16 v18; // w8
  __int16 v19; // w8
  void *v20; // x22
  void *v21; // x0
  void *v22; // x23
  __int64 v23; // x24
  void *i; // x25
  __int128 v26; // [xsp+0h] [xbp-120h] BYREF
  __int128 v27; // [xsp+10h] [xbp-110h]
  __int128 v28; // [xsp+20h] [xbp-100h]
  __int128 v29; // [xsp+30h] [xbp-F0h]
  _BYTE v30[18]; // [xsp+44h] [xbp-DCh] BYREF
  __int16 v31; // [xsp+56h] [xbp-CAh] BYREF
  _BYTE v32[128]; // [xsp+58h] [xbp-C8h] BYREF

  v7 = a5;
  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v31 = v7;
  v11 = objc_msgSend(v9, "mutableCopy");
  v12 = (char *)objc_msgSend(objc_retainAutorelease(v11), "mutableBytes");
  v13 = (unsigned int)objc_msgSend(v10, "containsString:", CFSTR(":"));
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
  if ( !objc_msgSend(v10, "length") )
  {
    v12[7] = 0;
    goto LABEL_28;
  }
  objc_msgSend(v11, "appendBytes:length:", "\xC0\x0C", 2);
  if ( v13 )
  {
    objc_msgSend(v11, "appendBytes:length:", &unk_10055F509, 6);
    if ( !v7 )
    {
      if ( (unsigned int)objc_msgSend(v10, "isFakeIp") )
        v18 = 256;
      else
        v18 = 15360;
      v31 = v18;
      objc_msgSend(v11, "appendBytes:length:", &v31, 2);
      goto LABEL_15;
    }
    goto LABEL_14;
  }
  objc_msgSend(v11, "appendBytes:length:", &unk_10055F510, 6);
  if ( v7 )
  {
LABEL_14:
    v31 = __rev16(v7);
    objc_msgSend(v11, "appendBytes:length:", &v31, 2);
    if ( v13 )
    {
LABEL_15:
      objc_msgSend(v11, "appendBytes:length:", &unk_10055F517, 2);
      inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v10), "UTF8String"), v30);
      objc_msgSend(v11, "appendBytes:length:", v30, 16);
      goto LABEL_28;
    }
    goto LABEL_20;
  }
  if ( (unsigned int)objc_msgSend(v10, "isFakeIp") )
    v19 = 256;
  else
    v19 = 15360;
  v31 = v19;
  objc_msgSend(v11, "appendBytes:length:", &v31, 2);
LABEL_20:
  objc_msgSend(v11, "appendBytes:length:", &unk_10055F51A, 2);
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "componentsSeparatedByString:", CFSTR(".")));
  v26 = 0u;
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  v21 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v26, v32, 16);
  if ( v21 )
  {
    v22 = v21;
    v23 = *(_QWORD *)v27;
    do
    {
      for ( i = 0; i != v22; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v27 != v23 )
          objc_enumerationMutation(v20);
        v30[0] = (unsigned __int8)objc_msgSend(*(id *)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)i), "intValue");
        objc_msgSend(v11, "appendBytes:length:", v30, 1);
      }
      v22 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v26, v32, 16);
    }
    while ( v22 );
  }
  objc_release(v20);
LABEL_28:
  objc_release(v10);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v11);
}