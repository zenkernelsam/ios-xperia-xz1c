// -[DLWServer save] @ 0x10006353c
void __cdecl -[DLWServer save](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSUUID *v4; // x20
  NSString *v5; // x21
  NSDate *v6; // x20
  NSString *v7; // x20
  NSUInteger v8; // x21
  void *v9; // x20
  NSString *v10; // x21
  unsigned __int8 v11; // w22
  void *v12; // x20
  void *v13; // x0
  void *v14; // x21
  __int64 v15; // x25
  void *i; // x26
  __int64 v17; // x22
  NSString *v18; // x23
  NSComparisonResult v19; // x24
  id v20; // x20
  __int128 v21; // [xsp+0h] [xbp-120h] BYREF
  __int128 v22; // [xsp+10h] [xbp-110h]
  __int128 v23; // [xsp+20h] [xbp-100h]
  __int128 v24; // [xsp+30h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v4, "UUIDString"));
    -[DLWServer setUuid:](self, "setUuid:", v5);
    objc_release(v5);
    objc_release(v4);
  }
  v6 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  -[DLWServer setUpdated:](self, "setUpdated:", v6);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v8 = -[NSString length](v7, "length");
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "allTypes"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v11 = (unsigned __int8)objc_msgSend(v9, "containsObject:", v10);
    objc_release(v10);
    objc_release(v9);
    if ( (v11 & 1) == 0 )
    {
      v23 = 0u;
      v24 = 0u;
      v21 = 0u;
      v22 = 0u;
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "allTypes", 0));
      v13 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
      if ( v13 )
      {
        v14 = v13;
        v15 = *(_QWORD *)v22;
        while ( 2 )
        {
          for ( i = 0; i != v14; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v22 != v15 )
              objc_enumerationMutation(v12);
            v17 = *(_QWORD *)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
            v18 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
            v19 = -[NSString compare:options:](v18, "compare:options:", v17, 1);
            objc_release(v18);
            if ( v19 == NSOrderedSame )
            {
              -[DLWServer setType:](self, "setType:", v17);
              goto LABEL_16;
            }
          }
          v14 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
          if ( v14 )
            continue;
          break;
        }
      }
LABEL_16:
      objc_release(v12);
    }
  }
  else
  {
    -[DLWServer setType:](self, "setType:", CFSTR("Shadowsocks"));
  }
  -[DLWServer upgrade](self, "upgrade");
  v20 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  objc_msgSend(v20, "addServer:", self);
  objc_release(v20);
}
