// -[DLWConfigReader queryProxies] @ 0x100106a6c
id __cdecl -[DLWConfigReader queryProxies](DLWConfigReader *self, SEL a2)
{
  id v3; // x21
  __int64 v4; // x1
  void *v5; // x0
  void *v6; // x24
  __int64 v7; // x19
  void *i; // x21
  void *v9; // x25
  void *v10; // x27
  void *v11; // x28
  id v12; // x25
  NSString *v14; // [xsp+8h] [xbp-138h]
  id obj; // [xsp+10h] [xbp-130h]
  id v16; // [xsp+18h] [xbp-128h]
  __int128 v17; // [xsp+20h] [xbp-120h] BYREF
  __int128 v18; // [xsp+30h] [xbp-110h]
  __int128 v19; // [xsp+40h] [xbp-100h]
  __int128 v20; // [xsp+50h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+60h] [xbp-E0h] BYREF

  v14 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("WHERE config MATCH('section:Proxy NOT name:COMMENT') ORDER BY created DESC")));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader executeQuery:](self, "executeQuery:"));
  v16 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v4);
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  obj = objc_retain(v3);
  v5 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v18;
    do
    {
      for ( i = 0; i != v6; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v18 != v7 )
          objc_enumerationMutation(obj);
        v9 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)i);
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("name")));
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("value")));
        v12 = objc_retainAutoreleasedReturnValue(
                +[DLWConfigReader parseProxyWithName:value:](
                  &OBJC_CLASS___DLWConfigReader,
                  "parseProxyWithName:value:",
                  v10,
                  v11));
        objc_release(v11);
        objc_release(v10);
        if ( v12 )
          objc_msgSend(v16, "addObject:", v12);
        objc_release(v12);
      }
      v6 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    }
    while ( v6 );
  }
  objc_release(obj);
  objc_release(obj);
  objc_release(v14);
  return objc_autoreleaseReturnValue(v16);
}
