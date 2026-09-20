// -[DLWTailscaleSocket dnsAnswerWithQueryPayload:ip:ttl:] @ 0x1001391cc
id __cdecl -[DLWTailscaleSocket dnsAnswerWithQueryPayload:ip:ttl:](
        DLWTailscaleSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  unsigned int v5; // w22
  id v7; // x19
  id v8; // x20
  void *v9; // x21
  char *v10; // x24
  unsigned int v11; // w23
  _BYTE *v12; // x25
  __int64 v13; // x0
  unsigned __int64 v14; // x8
  id v15; // x22
  void *v16; // x2
  unsigned int v17; // w8
  void *v18; // x0
  __int64 v19; // x3
  _BYTE v21[18]; // [xsp+Ch] [xbp-54h] BYREF
  __int16 v22; // [xsp+1Eh] [xbp-42h] BYREF

  v5 = a5;
  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v22 = v5;
  if ( objc_msgSend(v7, "length") )
  {
    v9 = objc_msgSend(v7, "mutableCopy");
    v10 = (char *)objc_msgSend(objc_retainAutorelease(v9), "mutableBytes");
    v11 = (unsigned int)objc_msgSend(v8, "containsString:", CFSTR(":"));
    *(_QWORD *)(v10 + 2) = 0x10001008081LL;
    *((_WORD *)v10 + 5) = 0;
    v12 = v10 + 12;
    v13 = (__int64)objc_msgSend(v9, "length");
    v14 = (unsigned __int64)&v10[v13];
    if ( v13 >= 13 )
    {
      do
      {
        if ( !*v12 )
          break;
        v12 += (unsigned __int8)*v12 + 1;
      }
      while ( (unsigned __int64)v12 < v14 );
    }
    if ( (unsigned __int64)(v12 + 5) > v14 )
      goto LABEL_6;
    objc_msgSend(v9, "setLength:", v12 - v10 + 5);
    if ( !objc_msgSend(v8, "length") )
    {
      v10[7] = 0;
LABEL_22:
      v15 = objc_retain(v9);
      goto LABEL_23;
    }
    objc_msgSend(v9, "appendBytes:length:", "\xC0\x0C", 2);
    if ( v11 )
      v16 = &unk_10055F840;
    else
      v16 = &unk_10055F847;
    objc_msgSend(v9, "appendBytes:length:", v16, 6);
    if ( v5 )
      v17 = v5;
    else
      v17 = 60;
    v22 = __rev16(v17);
    objc_msgSend(v9, "appendBytes:length:", &v22, 2);
    if ( v11 )
    {
      objc_msgSend(v9, "appendBytes:length:", &unk_10055F84E, 2);
      if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v8), "UTF8String"), v21) == 1 )
      {
        v18 = v9;
        v19 = 16;
LABEL_21:
        objc_msgSend(v18, "appendBytes:length:", v21, v19);
        goto LABEL_22;
      }
    }
    else
    {
      objc_msgSend(v9, "appendBytes:length:", &unk_10055F851, 2);
      if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v8), "UTF8String"), v21) == 1 )
      {
        v18 = v9;
        v19 = 4;
        goto LABEL_21;
      }
    }
LABEL_6:
    v15 = 0;
LABEL_23:
    objc_release(v9);
    goto LABEL_24;
  }
  v15 = 0;
LABEL_24:
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v15);
}
