// -[DLWMkcpObfsDNS rr] @ 0x10044fb1c
NSMutableData *__cdecl -[DLWMkcpObfsDNS rr](DLWMkcpObfsDNS *self, SEL a2)
{
  NSString *domain; // x0
  NSString *v4; // x20
  NSUInteger v5; // x21
  NSString *v6; // x20
  NSArray *v7; // x21
  NSArray *v8; // x20
  void *v9; // x0
  void *v10; // x22
  __int64 v11; // x23
  __int64 v12; // x21
  void *i; // x24
  NSMutableData *v14; // x0
  NSString *v15; // x8
  NSArray *v16; // x20
  void *v17; // x0
  void *v18; // x21
  __int64 v19; // x26
  void *j; // x27
  void *v21; // x22
  __int128 v23; // [xsp+0h] [xbp-1F0h] BYREF
  __int128 v24; // [xsp+10h] [xbp-1E0h]
  __int128 v25; // [xsp+20h] [xbp-1D0h]
  __int128 v26; // [xsp+30h] [xbp-1C0h]
  __int16 v27; // [xsp+44h] [xbp-1ACh] BYREF
  __int64 v28; // [xsp+46h] [xbp-1AAh]
  __int16 v29; // [xsp+4Eh] [xbp-1A2h]
  __int128 v30; // [xsp+50h] [xbp-1A0h] BYREF
  __int128 v31; // [xsp+60h] [xbp-190h]
  __int128 v32; // [xsp+70h] [xbp-180h]
  __int128 v33; // [xsp+80h] [xbp-170h]
  __int16 v34; // [xsp+94h] [xbp-15Ch] BYREF
  unsigned __int8 v35; // [xsp+97h] [xbp-159h] BYREF
  _BYTE v36[128]; // [xsp+98h] [xbp-158h] BYREF
  _BYTE v37[128]; // [xsp+118h] [xbp-D8h] BYREF

  domain = self->_domain;
  if ( !domain )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS domain](self, "domain"));
    v5 = -[NSString length](v4, "length");
    objc_release(v4);
    if ( !v5 )
      -[DLWMkcpObfsDNS setDomain:](self, "setDomain:", CFSTR("www.baidu.com"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS domain](self, "domain"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSString componentsSeparatedByString:](v6, "componentsSeparatedByString:", CFSTR(".")));
    objc_release(v6);
    v32 = 0u;
    v33 = 0u;
    v30 = 0u;
    v31 = 0u;
    v8 = objc_retain(v7);
    v9 = -[NSArray countByEnumeratingWithState:objects:count:](
           v8,
           "countByEnumeratingWithState:objects:count:",
           &v30,
           v37,
           16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v31;
      v12 = 17;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v31 != v11 )
            objc_enumerationMutation(v8);
          v12 += (__int64)objc_msgSend(*(id *)(*((_QWORD *)&v30 + 1) + 8LL * (_QWORD)i), "length") + 1;
        }
        v10 = -[NSArray countByEnumeratingWithState:objects:count:](
                v8,
                "countByEnumeratingWithState:objects:count:",
                &v30,
                v37,
                16);
      }
      while ( v10 );
    }
    else
    {
      v12 = 17;
    }
    objc_release(v8);
    v14 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v12));
    v15 = self->_domain;
    self->_domain = (NSString *)&v14->super.super.isa;
    objc_release(v15);
    v27 = __rev16(-[DLWMkcpObfsDNS number](self, "number"));
    v28 = 16777217;
    v29 = 0;
    -[NSString appendBytes:length:](self->_domain, "appendBytes:length:", &v27, 12);
    v25 = 0u;
    v26 = 0u;
    v23 = 0u;
    v24 = 0u;
    v16 = objc_retain(v8);
    v17 = -[NSArray countByEnumeratingWithState:objects:count:](
            v16,
            "countByEnumeratingWithState:objects:count:",
            &v23,
            v36,
            16);
    if ( v17 )
    {
      v18 = v17;
      v19 = *(_QWORD *)v24;
      do
      {
        for ( j = 0; j != v18; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v24 != v19 )
            objc_enumerationMutation(v16);
          v21 = *(void **)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)j);
          v35 = (unsigned __int8)objc_msgSend(v21, "length", (_QWORD)v23);
          -[NSString appendBytes:length:](self->_domain, "appendBytes:length:", &v35, 1);
          -[NSString appendBytes:length:](
            self->_domain,
            "appendBytes:length:",
            objc_msgSend(objc_retainAutorelease(v21), "UTF8String"),
            objc_msgSend(v21, "length"));
        }
        v18 = -[NSArray countByEnumeratingWithState:objects:count:](
                v16,
                "countByEnumeratingWithState:objects:count:",
                &v23,
                v36,
                16);
      }
      while ( v18 );
    }
    objc_release(v16);
    v35 = 0;
    -[NSString appendBytes:length:](self->_domain, "appendBytes:length:", &v35, 1);
    v34 = 256;
    -[NSString appendBytes:length:](self->_domain, "appendBytes:length:", &v34, 2);
    v34 = 256;
    -[NSString appendBytes:length:](self->_domain, "appendBytes:length:", &v34, 2);
    objc_release(v16);
    domain = self->_domain;
  }
  return (NSMutableData *)objc_retainAutoreleaseReturnValue(domain);
}
