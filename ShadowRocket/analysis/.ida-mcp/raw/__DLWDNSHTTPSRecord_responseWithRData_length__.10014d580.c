// +[DLWDNSHTTPSRecord responseWithRData:length:] @ 0x10014d580
id __cdecl +[DLWDNSHTTPSRecord responseWithRData:length:](id a1, SEL a2, const char *a3, unsigned __int16 a4)
{
  DLWDNSHTTPSRecord *v4; // x24
  int v5; // w20
  DLWDNSHTTPSRecord *v7; // x19
  const char *v8; // x26
  const char *v9; // x22
  unsigned int v10; // t1
  void *v11; // x20
  unsigned __int8 *v12; // x21
  __int64 v13; // x24
  void *v14; // x0
  void *v15; // x21
  void *v16; // x23
  unsigned __int8 *v17; // x22
  signed int v19; // w8
  int v20; // w9
  unsigned __int16 v21; // w10
  unsigned int v22; // w25
  __int64 v23; // x23
  _BOOL4 v24; // w10
  void *v25; // x24
  int v26; // w8
  unsigned __int16 v27; // w28
  NSString *v28; // x25
  void *v29; // x22
  void *v30; // x23
  unsigned __int8 *v31; // x22
  __int64 v32; // x24
  unsigned int v33; // t1
  unsigned __int8 *v34; // x25
  void *v35; // x22
  void *v36; // x22
  void *v37; // x24
  int v38; // w8
  unsigned __int16 v39; // w28
  NSString *v40; // x25
  void *v41; // x22
  NSData *v42; // x22
  char v43[46]; // [xsp+Ah] [xbp-86h] BYREF

  v4 = 0;
  if ( a3 )
  {
    v5 = a4;
    if ( a4 >= 3u )
    {
      v7 = objc_alloc_init(&OBJC_CLASS___DLWDNSHTTPSRecord);
      v8 = &a3[v5];
      v10 = *(unsigned __int16 *)a3;
      v9 = a3 + 2;
      -[DLWDNSHTTPSRecord setPriority:](v7, "setPriority:", bswap32(v10) >> 16);
      v11 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
      while ( 1 )
      {
        v12 = (unsigned __int8 *)(v9 + 1);
        v13 = *(unsigned __int8 *)v9;
        if ( !*v9 )
          break;
        v9 = (const char *)&v12[v13];
        if ( &v12[v13] <= (unsigned __int8 *)v8 )
        {
          if ( objc_msgSend(v11, "length") )
            objc_msgSend(v11, "appendString:", CFSTR("."));
          v14 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithBytes:length:encoding:", v12, v13, 4);
          if ( v14 )
          {
            v15 = v14;
            objc_msgSend(v11, "appendString:", v14);
            objc_release(v15);
            if ( v9 < v8 )
              continue;
          }
        }
LABEL_10:
        v4 = 0;
        goto LABEL_17;
      }
      if ( objc_msgSend(v11, "length") )
      {
        v16 = objc_msgSend(v11, "copy");
        -[DLWDNSHTTPSRecord setTargetName:](v7, "setTargetName:", v16);
        objc_release(v16);
      }
      else
      {
        -[DLWDNSHTTPSRecord setTargetName:](v7, "setTargetName:", CFSTR("."));
      }
      if ( -[DLWDNSHTTPSRecord priority](v7, "priority")
        && (v17 = (unsigned __int8 *)(v9 + 5), v17 <= (unsigned __int8 *)v8) )
      {
        LOWORD(v19) = 0;
        v20 = 1;
        while ( 1 )
        {
          v4 = 0;
          v21 = v19;
          v19 = bswap32(*(unsigned __int16 *)v12) >> 16;
          v22 = *((unsigned __int16 *)v12 + 1);
          v23 = __rev16(v22);
          v12 = &v17[v23];
          v24 = v19 > (unsigned int)v21;
          if ( &v17[v23] > (unsigned __int8 *)v8 || ((v20 | v24) & 1) == 0 )
            break;
          if ( v19 > 3 )
          {
            switch ( v19 )
            {
              case 4:
                v4 = 0;
                if ( !v22 || (v23 & 3) != 0 )
                  goto LABEL_17;
                v37 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
                if ( (unsigned int)v23 >= 4 )
                {
                  v38 = 0;
                  v39 = 4;
                  do
                  {
                    if ( inet_ntop(2, &v17[v38], v43, 0x10u) )
                    {
                      v40 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v43));
                      objc_msgSend(v37, "addObject:", v40);
                      objc_release(v40);
                    }
                    v38 = v39;
                    v39 += 4;
                  }
                  while ( v38 + 4 <= (unsigned int)v23 );
                }
                v41 = objc_msgSend(v37, "copy");
                -[DLWDNSHTTPSRecord setIpv4Hints:](v7, "setIpv4Hints:", v41);
                objc_release(v41);
                objc_release(v37);
                LOWORD(v19) = 4;
                break;
              case 5:
                v42 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v17, v23));
                -[DLWDNSHTTPSRecord setEch:](v7, "setEch:", v42);
                objc_release(v42);
                LOWORD(v19) = 5;
                break;
              case 6:
                v4 = 0;
                if ( !v22 || (v23 & 0xF) != 0 )
                  goto LABEL_17;
                v25 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
                if ( (unsigned int)v23 >= 0x10 )
                {
                  v26 = 0;
                  v27 = 16;
                  do
                  {
                    if ( inet_ntop(30, &v17[v26], v43, 0x2Eu) )
                    {
                      v28 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v43));
                      objc_msgSend(v25, "addObject:", v28);
                      objc_release(v28);
                    }
                    v26 = v27;
                    v27 += 16;
                  }
                  while ( v26 + 16 <= (unsigned int)v23 );
                }
                v29 = objc_msgSend(v25, "copy");
                -[DLWDNSHTTPSRecord setIpv6Hints:](v7, "setIpv6Hints:", v29);
                objc_release(v29);
                objc_release(v25);
                LOWORD(v19) = 6;
                break;
            }
          }
          else
          {
            switch ( v19 )
            {
              case 1:
                v30 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
                if ( v22 )
                {
                  while ( 1 )
                  {
                    v33 = *v17;
                    v31 = v17 + 1;
                    v32 = v33;
                    v34 = &v31[v33];
                    if ( v34 > v12 )
                      break;
                    v35 = objc_msgSend(
                            objc_alloc((Class)&OBJC_CLASS___NSString),
                            "initWithBytes:length:encoding:",
                            v31,
                            v32,
                            4);
                    if ( v35 )
                      objc_msgSend(v30, "addObject:", v35);
                    objc_release(v35);
                    v17 = v34;
                    if ( v34 >= v12 )
                      goto LABEL_44;
                  }
                  objc_release(v30);
                  goto LABEL_10;
                }
LABEL_44:
                v36 = objc_msgSend(v30, "copy");
                -[DLWDNSHTTPSRecord setAlpn:](v7, "setAlpn:", v36);
                objc_release(v36);
                objc_release(v30);
                LOWORD(v19) = 1;
                break;
              case 2:
                -[DLWDNSHTTPSRecord setNoDefaultALPN:](v7, "setNoDefaultALPN:", 1);
                LOWORD(v19) = 2;
                break;
              case 3:
                if ( v22 != 512 )
                  goto LABEL_10;
                -[DLWDNSHTTPSRecord setPort:](v7, "setPort:", bswap32(*(unsigned __int16 *)v17) >> 16);
                LOWORD(v19) = 3;
                break;
            }
          }
          v20 = 0;
          v17 = v12 + 4;
          if ( v12 + 4 > (unsigned __int8 *)v8 )
            goto LABEL_16;
        }
      }
      else
      {
LABEL_16:
        v4 = objc_retain(v7);
      }
LABEL_17:
      objc_release(v11);
      objc_release(v7);
    }
  }
  return objc_autoreleaseReturnValue(v4);
}
