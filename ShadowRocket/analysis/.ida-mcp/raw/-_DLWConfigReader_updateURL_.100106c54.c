// -[DLWConfigReader updateURL] @ 0x100106c54
id __cdecl -[DLWConfigReader updateURL](DLWConfigReader *self, SEL a2)
{
  NSString *v3; // x19
  id v4; // x20
  void *v5; // x0
  void *v6; // x23
  __int64 v7; // x27
  void *i; // x28
  void *v9; // x24
  void *v10; // x25
  unsigned __int8 v11; // w26
  NSURL *v12; // x21
  void *v13; // x22
  __int128 v15; // [xsp+0h] [xbp-120h] BYREF
  __int128 v16; // [xsp+10h] [xbp-110h]
  __int128 v17; // [xsp+20h] [xbp-100h]
  __int128 v18; // [xsp+30h] [xbp-F0h]
  _BYTE v19[128]; // [xsp+40h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("WHERE config MATCH('section:general AND name:update-url') ORDER BY created DESC")));
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v4 = objc_retain(objc_retainAutoreleasedReturnValue(-[DLWConfigReader executeQuery:](self, "executeQuery:", v3)));
  v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v16;
    while ( 2 )
    {
      for ( i = 0; i != v6; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v16 != v7 )
          objc_enumerationMutation(v4);
        v9 = *(void **)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i);
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("name"), (_QWORD)v15));
        v11 = (unsigned __int8)objc_msgSend(v10, "isEqualToString:", CFSTR("update-url"));
        objc_release(v10);
        if ( (v11 & 1) != 0 )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("value")));
          v12 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v13));
          objc_release(v13);
          goto LABEL_11;
        }
      }
      v6 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
      if ( v6 )
        continue;
      break;
    }
  }
  v12 = 0;
LABEL_11:
  objc_release(v4);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v12);
}
