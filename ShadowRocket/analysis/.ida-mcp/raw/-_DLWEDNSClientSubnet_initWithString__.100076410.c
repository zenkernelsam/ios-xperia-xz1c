// -[DLWEDNSClientSubnet initWithString:] @ 0x100076410
DLWEDNSClientSubnet *__cdecl -[DLWEDNSClientSubnet initWithString:](DLWEDNSClientSubnet *self, SEL a2, id a3)
{
  id v4; // x19
  DLWEDNSClientSubnet *v5; // x20
  void *v6; // x19
  void *v7; // x0
  void *v8; // x22
  __int64 v9; // x23
  void *i; // x21
  void *v11; // x26
  char *v12; // x27
  id v13; // x0
  void *v14; // x26
  unsigned __int8 v15; // w27
  void *v16; // x28
  void *v17; // x26
  NSData *v18; // x28
  unsigned __int8 v19; // w8
  void *v20; // x4
  DLWEDNSClientSubnet *v21; // x0
  __int64 v22; // x3
  NSData *v23; // x28
  unsigned __int8 v24; // w8
  void *v25; // x27
  void *v26; // x0
  __int64 v27; // x24
  __int64 v28; // x28
  void *v29; // x19
  unsigned __int8 v30; // w25
  id v32; // [xsp+8h] [xbp-158h]
  DLWEDNSClientSubnet *v33; // [xsp+10h] [xbp-150h]
  void *v34; // [xsp+18h] [xbp-148h]
  __int128 v35; // [xsp+20h] [xbp-140h] BYREF
  __int128 v36; // [xsp+30h] [xbp-130h]
  __int128 v37; // [xsp+40h] [xbp-120h]
  __int128 v38; // [xsp+50h] [xbp-110h]
  objc_super v39; // [xsp+60h] [xbp-100h] BYREF
  _DWORD v40[4]; // [xsp+70h] [xbp-F0h] BYREF
  _BYTE v41[128]; // [xsp+80h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v39.receiver = self;
  v39.super_class = (Class)&OBJC_CLASS___DLWEDNSClientSubnet;
  v5 = -[DLWEDNSClientSubnet init](&v39, "init");
  if ( v5 && objc_msgSend(v4, "length") )
  {
    v32 = v4;
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR("|")));
    v35 = 0u;
    v36 = 0u;
    v37 = 0u;
    v38 = 0u;
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v35, v41, 16);
    if ( !v7 )
      goto LABEL_36;
    v8 = v7;
    v9 = *(_QWORD *)v36;
    v33 = v5;
    v34 = v6;
    while ( 1 )
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v36 != v9 )
          objc_enumerationMutation(v6);
        v11 = *(void **)(*((_QWORD *)&v35 + 1) + 8LL * (_QWORD)i);
        if ( objc_msgSend(v11, "length") )
        {
          v12 = (char *)objc_msgSend(v11, "rangeOfString:", CFSTR("/"));
          v13 = objc_retain(v11);
          v14 = v13;
          if ( v12 == (char *)0x7FFFFFFFFFFFFFFFLL )
          {
            v15 = 0;
          }
          else
          {
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "substringToIndex:", v12));
            objc_release(v14);
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "substringFromIndex:", v12 + 1));
            v15 = (unsigned __int8)objc_msgSend(v17, "intValue");
            objc_release(v17);
            v14 = v16;
          }
          if ( (unsigned int)objc_msgSend(v14, "containsString:", CFSTR(":")) )
          {
            v18 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address6](v5, "address6"));
            objc_release(v18);
            if ( !v18 && inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v14), "UTF8String"), v40) == 1 )
            {
              if ( (unsigned __int8)(v15 - 57) >= 0xC8u )
                v19 = v15;
              else
                v19 = 56;
              -[DLWEDNSClientSubnet setPrefix6:](v5, "setPrefix6:", v19);
              v20 = (void *)-[DLWEDNSClientSubnet prefix6](v5, "prefix6");
              v21 = v5;
              v22 = 16;
              goto LABEL_32;
            }
          }
          else
          {
            v23 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address](v5, "address"));
            objc_release(v23);
            if ( !v23 )
            {
              if ( (unsigned __int8)(v15 - 33) >= 0xE0u )
                v24 = v15;
              else
                v24 = 32;
              -[DLWEDNSClientSubnet setPrefix:](v5, "setPrefix:", v24);
              if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v14), "UTF8String"), v40) != 1 )
              {
                v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "componentsSeparatedByString:", CFSTR(".")));
                v26 = objc_msgSend(v25, "count");
                if ( (unsigned __int64)v26 >= 4 )
                  v27 = 4;
                else
                  v27 = (__int64)v26;
                v40[0] = 0;
                if ( v26 )
                {
                  v28 = 0;
                  do
                  {
                    v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "objectAtIndexedSubscript:", v28));
                    v30 = (unsigned __int8)objc_msgSend(v29, "intValue");
                    objc_release(v29);
                    *((_BYTE *)v40 + v28++) = v30;
                  }
                  while ( v27 != v28 );
                }
                objc_release(v25);
                v5 = v33;
                v6 = v34;
              }
              v20 = (void *)-[DLWEDNSClientSubnet prefix](v5, "prefix");
              v21 = v5;
              v22 = 4;
LABEL_32:
              -[DLWEDNSClientSubnet parseAddress:length:prefix:](v21, "parseAddress:length:prefix:", v40, v22, v20);
            }
          }
          objc_release(v14);
          continue;
        }
      }
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v35, v41, 16);
      if ( !v8 )
      {
LABEL_36:
        objc_release(v6);
        v4 = v32;
        break;
      }
    }
  }
  objc_release(v4);
  return v5;
}
