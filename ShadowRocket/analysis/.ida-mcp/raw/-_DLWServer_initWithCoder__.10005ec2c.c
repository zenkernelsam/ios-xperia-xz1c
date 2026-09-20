// -[DLWServer initWithCoder:] @ 0x10005ec2c
DLWServer *__cdecl -[DLWServer initWithCoder:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServer *v5; // x0
  DLWServer *v6; // x20
  void *v7; // x21
  void *v8; // x22
  void *v9; // x0
  void *v10; // x23
  __int64 v11; // x27
  void *i; // x28
  __int64 v13; // x24
  void *v14; // x25
  void *v15; // x26
  NSString *v16; // x22
  NSUInteger v17; // x23
  NSUUID *v18; // x22
  NSString *v19; // x23
  void *v20; // x0
  void *v21; // x22
  NSString *v22; // x0
  void *v23; // x8
  NSDate *v24; // x22
  double v25; // d0
  NSString *v26; // x22
  NSString *v27; // x23
  unsigned int v28; // w24
  __int128 v30; // [xsp+0h] [xbp-130h] BYREF
  __int128 v31; // [xsp+10h] [xbp-120h]
  __int128 v32; // [xsp+20h] [xbp-110h]
  __int128 v33; // [xsp+30h] [xbp-100h]
  objc_super v34; // [xsp+40h] [xbp-F0h] BYREF
  _BYTE v35[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v34.receiver = self;
  v34.super_class = (Class)&OBJC_CLASS___DLWServer;
  v5 = -[DLWServer init](&v34, "init");
  v6 = v5;
  if ( v5 )
  {
    v5->_lock._os_unfair_lock_opaque = 0;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(v5), "map"));
    v30 = 0u;
    v31 = 0u;
    v32 = 0u;
    v33 = 0u;
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(v6), "properties", 0));
    v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v30, v35, 16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v31;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v31 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(_QWORD *)(*((_QWORD *)&v30 + 1) + 8LL * (_QWORD)i);
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "objectForKeyedSubscript:", v13));
          if ( !v14 || (v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectForKey:", v14))) == 0 )
            v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectForKey:", v13));
          -[DLWServer safeSetValue:forKey:](v6, "safeSetValue:forKey:", v15, v13);
          objc_release(v14);
          objc_release(v15);
        }
        v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v30, v35, 16);
      }
      while ( v10 );
    }
    objc_release(v8);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v6, "uuid"));
    v17 = -[NSString length](v16, "length");
    objc_release(v16);
    if ( !v17 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
      v19 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v18, "UUIDString"));
      -[DLWServer setUuid:](v6, "setUuid:", v19);
      objc_release(v19);
      objc_release(v18);
    }
    if ( !qword_100801478 )
    {
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectForKey:", CFSTR("selected")));
      v21 = v20;
      if ( v20
        && (objc_opt_respondsToSelector(v20, "boolValue") & 1) != 0
        && (unsigned int)objc_msgSend(v21, "boolValue") )
      {
        v22 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v6, "uuid"));
        v23 = (void *)qword_100801478;
        qword_100801478 = (__int64)v22;
        objc_release(v23);
      }
      objc_release(v21);
    }
    if ( !-[DLWServer weight](v6, "weight") )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
      -[NSDate timeIntervalSince1970](v24, "timeIntervalSince1970");
      -[DLWServer setWeight:](v6, "setWeight:", (unsigned int)v25);
      objc_release(v24);
    }
    if ( !-[DLWServer ota](v6, "ota") )
      goto LABEL_27;
    v26 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v6, "type"));
    if ( -[NSString isEqualToString:](v26, "isEqualToString:", CFSTR("Vmess")) )
    {
      objc_release(v26);
    }
    else
    {
      v27 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v6, "type"));
      v28 = -[NSString isEqualToString:](v27, "isEqualToString:", CFSTR("VLESS"));
      objc_release(v27);
      objc_release(v26);
      if ( !v28 )
      {
LABEL_27:
        v6->_settings = 0;
        -[DLWServer upgrade](v6, "upgrade");
        objc_release(v7);
        goto LABEL_28;
      }
    }
    -[DLWServer setTls:](v6, "setTls:", 1);
    -[DLWServer setOta:](v6, "setOta:", 0);
    goto LABEL_27;
  }
LABEL_28:
  objc_release(v4);
  return v6;
}
