// -[DLWServer initWithDictionary:] @ 0x10005fda4
DLWServer *__cdecl -[DLWServer initWithDictionary:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServer *v5; // x0
  DLWServer *v6; // x20
  void *v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x25
  void *i; // x26
  __int64 v12; // x23
  void *v13; // x24
  NSString *v14; // x21
  NSUInteger v15; // x22
  NSUUID *v16; // x21
  NSString *v17; // x22
  NSDate *v18; // x21
  double v19; // d0
  void *v20; // x0
  __int128 v22; // [xsp+0h] [xbp-130h] BYREF
  __int128 v23; // [xsp+10h] [xbp-120h]
  __int128 v24; // [xsp+20h] [xbp-110h]
  __int128 v25; // [xsp+30h] [xbp-100h]
  objc_super v26; // [xsp+48h] [xbp-E8h] BYREF
  _BYTE v27[128]; // [xsp+58h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  v26.receiver = self;
  v26.super_class = (Class)&OBJC_CLASS___DLWServer;
  v5 = -[DLWServer init](&v26, "init");
  v6 = v5;
  if ( v5 )
  {
    v5->_lock._os_unfair_lock_opaque = 0;
    v24 = 0u;
    v25 = 0u;
    v22 = 0u;
    v23 = 0u;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(v5), "properties", 0));
    v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v22, v27, 16);
    if ( v8 )
    {
      v9 = v8;
      v10 = *(_QWORD *)v23;
      do
      {
        for ( i = 0; i != v9; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v23 != v10 )
            objc_enumerationMutation(v7);
          v12 = *(_QWORD *)(*((_QWORD *)&v22 + 1) + 8LL * (_QWORD)i);
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKey:", v12));
          -[DLWServer safeSetValue:forKey:](v6, "safeSetValue:forKey:", v13, v12);
          objc_release(v13);
        }
        v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v22, v27, 16);
      }
      while ( v9 );
    }
    objc_release(v7);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v6, "uuid"));
    v15 = -[NSString length](v14, "length");
    objc_release(v14);
    if ( !v15 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
      v17 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v16, "UUIDString"));
      -[DLWServer setUuid:](v6, "setUuid:", v17);
      objc_release(v17);
      objc_release(v16);
    }
    if ( !-[DLWServer weight](v6, "weight") )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
      -[NSDate timeIntervalSince1970](v18, "timeIntervalSince1970");
      -[DLWServer setWeight:](v6, "setWeight:", (unsigned int)v19);
      objc_release(v18);
    }
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("udp")));
    if ( v20 )
    {
      objc_release(v20);
    }
    else if ( -[DLWServer supportsUdp](v6, "supportsUdp") )
    {
      -[DLWServer setUdp:](v6, "setUdp:", 1);
    }
    -[DLWServer upgrade](v6, "upgrade");
    v6->_settings = 0;
  }
  objc_release(v4);
  return v6;
}
