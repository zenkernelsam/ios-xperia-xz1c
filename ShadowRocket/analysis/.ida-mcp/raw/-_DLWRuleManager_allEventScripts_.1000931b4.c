// -[DLWRuleManager allEventScripts] @ 0x1000931b4
id __cdecl -[DLWRuleManager allEventScripts](DLWRuleManager *self, SEL a2)
{
  NSDictionary *v2; // x20
  id v3; // x19
  __int64 v4; // x1
  id v5; // x20
  void *v6; // x21
  void *v7; // x0
  void *v8; // x22
  __int64 v9; // x24
  void *v10; // x25
  void *v11; // x23
  __int128 v13; // [xsp+0h] [xbp-110h] BYREF
  __int128 v14; // [xsp+10h] [xbp-100h]
  __int128 v15; // [xsp+20h] [xbp-F0h]
  __int128 v16; // [xsp+30h] [xbp-E0h]
  _BYTE v17[128]; // [xsp+48h] [xbp-C8h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("event")));
  objc_release(v2);
  if ( v3 )
  {
    v5 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v4);
    v13 = 0u;
    v14 = 0u;
    v15 = 0u;
    v16 = 0u;
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectEnumerator", 0));
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v14;
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v14 != v9 )
            objc_enumerationMutation(v6);
          v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)v10), "toDictionary"));
          objc_msgSend(v5, "addObject:", v11);
          objc_release(v11);
          v10 = (char *)v10 + 1;
        }
        while ( v8 != v10 );
        v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
      }
      while ( v8 );
    }
    objc_release(v6);
  }
  else
  {
    v5 = objc_retain(__NSArray0__);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
