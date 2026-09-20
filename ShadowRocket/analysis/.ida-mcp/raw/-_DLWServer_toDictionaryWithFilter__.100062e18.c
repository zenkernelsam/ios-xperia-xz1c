// -[DLWServer toDictionaryWithFilter:] @ 0x100062e18
id __cdecl -[DLWServer toDictionaryWithFilter:](DLWServer *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  NSString *v5; // x21
  NSUUID *v6; // x21
  NSString *v7; // x22
  void *v8; // x21
  id v9; // x22
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x28
  void *v13; // x24
  __int64 v14; // x25
  void *v15; // x26
  unsigned __int8 v16; // w27
  void *v17; // x26
  __int64 v18; // x0
  __int64 v19; // x0
  __int64 v20; // x0
  id v21; // x19
  void *v22; // x20
  __int128 v24; // [xsp+0h] [xbp-120h] BYREF
  __int128 v25; // [xsp+10h] [xbp-110h]
  __int128 v26; // [xsp+20h] [xbp-100h]
  __int128 v27; // [xsp+30h] [xbp-F0h]
  _BYTE v28[128]; // [xsp+40h] [xbp-E0h] BYREF

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  objc_release(v5);
  if ( !v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v6, "UUIDString"));
    -[DLWServer setUuid:](self, "setUuid:", v7);
    objc_release(v7);
    objc_release(v6);
  }
  v8 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  v24 = 0u;
  v25 = 0u;
  v26 = 0u;
  v27 = 0u;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer properties](self, "properties", 0));
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v24, v28, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v25;
    do
    {
      v13 = 0;
      do
      {
        if ( *(_QWORD *)v25 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(_QWORD *)(*((_QWORD *)&v24 + 1) + 8LL * (_QWORD)v13);
        if ( !v3
          || (v15 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "skipKeys")),
              v16 = (unsigned __int8)objc_msgSend(v15, "containsObject:", v14),
              objc_release(v15),
              (v16 & 1) == 0) )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWServer valueForKey:](self, "valueForKey:", v14));
          if ( v17 )
          {
            if ( !v3
              || ((v18 = objc_opt_class(&OBJC_CLASS___NSString), (objc_opt_isKindOfClass(v17, v18) & 1) == 0)
               || objc_msgSend(v17, "length") && ((unsigned int)objc_msgSend(v17, "isEqual:", CFSTR("none")) & 1) == 0)
              && ((v19 = objc_opt_class(&OBJC_CLASS___NSNumber), (objc_opt_isKindOfClass(v17, v19) & 1) == 0)
               || (unsigned int)objc_msgSend(v17, "intValue"))
              && ((v20 = objc_opt_class(&OBJC_CLASS___NSDictionary), (objc_opt_isKindOfClass(v17, v20) & 1) == 0)
               || objc_msgSend(v17, "count")) )
            {
              objc_msgSend(v8, "setObject:forKey:", v17, v14);
            }
          }
          objc_release(v17);
        }
        v13 = (char *)v13 + 1;
      }
      while ( v11 != v13 );
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v24, v28, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  if ( !v3 )
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParams](self, "obfsParams"));
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "legacyDictionaryRepresentation"));
    objc_msgSend(v8, "setObject:forKeyedSubscript:", v22, CFSTR("obfsParams"));
    objc_release(v22);
    objc_release(v21);
  }
  return objc_autoreleaseReturnValue(v8);
}
