// -[DLWRuleManager parseDnsServers:] @ 0x10008bc88
id __cdecl -[DLWRuleManager parseDnsServers:](DLWRuleManager *self, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  __int64 v5; // x1
  void *v6; // x20
  id v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x24
  void *i; // x25
  void *v12; // x23
  void *v13; // x23
  id v14; // x21
  __int128 v16; // [xsp+0h] [xbp-110h] BYREF
  __int128 v17; // [xsp+10h] [xbp-100h]
  __int128 v18; // [xsp+20h] [xbp-F0h]
  __int128 v19; // [xsp+30h] [xbp-E0h]
  _BYTE v20[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retain(a3);
  if ( v3
    && (v4 = objc_opt_class(&OBJC_CLASS___NSArray), (objc_opt_isKindOfClass(v3, v4) & 1) != 0)
    && objc_msgSend(v3, "count") )
  {
    v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v5);
    v16 = 0u;
    v17 = 0u;
    v18 = 0u;
    v19 = 0u;
    v7 = objc_retain(v3);
    v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
    if ( v8 )
    {
      v9 = v8;
      v10 = *(_QWORD *)v17;
      do
      {
        for ( i = 0; i != v9; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v17 != v10 )
            objc_enumerationMutation(v7);
          v12 = *(void **)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)i);
          if ( objc_msgSend(v12, "length", (_QWORD)v16) )
          {
            v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "dlw_stripSpace"));
            objc_msgSend(v6, "addObject:", v13);
            objc_release(v13);
          }
        }
        v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
      }
      while ( v9 );
    }
    objc_release(v7);
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "allObjects"));
    objc_release(v6);
  }
  else
  {
    v14 = objc_retain(__NSArray0__);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v14);
}
