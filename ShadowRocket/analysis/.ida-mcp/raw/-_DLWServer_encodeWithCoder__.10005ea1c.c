// -[DLWServer encodeWithCoder:] @ 0x10005ea1c
void __cdecl -[DLWServer encodeWithCoder:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x20
  NSString *v5; // x21
  NSUInteger v6; // x22
  NSUUID *v7; // x21
  NSString *v8; // x22
  void *v9; // x21
  void *v10; // x0
  void *v11; // x22
  __int64 v12; // x27
  void *i; // x24
  __CFString *v14; // x26
  void *v15; // x25
  __int64 v16; // x0
  void *v17; // x0
  void *v18; // x2
  const __CFString *v19; // x3
  __int128 v20; // [xsp+0h] [xbp-120h] BYREF
  __int128 v21; // [xsp+10h] [xbp-110h]
  __int128 v22; // [xsp+20h] [xbp-100h]
  __int128 v23; // [xsp+30h] [xbp-F0h]
  _BYTE v24[128]; // [xsp+40h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  v6 = -[NSString length](v5, "length");
  objc_release(v5);
  if ( !v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v8 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v7, "UUIDString"));
    -[DLWServer setUuid:](self, "setUuid:", v8);
    objc_release(v8);
    objc_release(v7);
  }
  v22 = 0u;
  v23 = 0u;
  v20 = 0u;
  v21 = 0u;
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "properties", 0));
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v21;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v21 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(__CFString **)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)i);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWServer valueForKey:](self, "valueForKey:", v14));
        if ( v15 )
        {
          v16 = objc_opt_class(&OBJC_CLASS___NSString);
          if ( (objc_opt_isKindOfClass(v15, v16) & 1) == 0 || objc_msgSend(v15, "length") )
          {
            if ( (unsigned int)-[__CFString isEqualToString:](v14, "isEqualToString:", CFSTR("path")) )
            {
              v17 = v4;
              v18 = v15;
              v19 = CFSTR("file");
            }
            else
            {
              v17 = v4;
              v18 = v15;
              v19 = v14;
            }
            objc_msgSend(v17, "encodeObject:forKey:", v18, v19);
          }
        }
        objc_release(v15);
      }
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  objc_release(v4);
}
