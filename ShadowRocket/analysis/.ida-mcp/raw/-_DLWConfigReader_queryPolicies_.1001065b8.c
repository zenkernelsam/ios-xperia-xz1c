// -[DLWConfigReader queryPolicies] @ 0x1001065b8
id __cdecl -[DLWConfigReader queryPolicies](DLWConfigReader *self, SEL a2)
{
  id v2; // x20
  __int64 v3; // x1
  void *v4; // x19
  id v5; // x20
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x25
  void *v9; // x26
  void *v10; // x23
  void *v11; // x24
  void *v12; // x21
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-D8h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader queryWithSection:](self, "queryWithSection:", CFSTR("proxygroup")));
  v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v3);
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v5 = objc_retain(v2);
  v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v15;
    do
    {
      v9 = 0;
      do
      {
        if ( *(_QWORD *)v15 != v8 )
          objc_enumerationMutation(v5);
        v10 = objc_retainAutoreleasedReturnValue(
                objc_msgSend(
                  *(id *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v9),
                  "objectForKeyedSubscript:",
                  CFSTR("name"),
                  (_QWORD)v14));
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "uppercaseString"));
        objc_msgSend(v4, "addObject:", v11);
        objc_release(v11);
        objc_release(v10);
        v9 = (char *)v9 + 1;
      }
      while ( v7 != v9 );
      v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
    }
    while ( v7 );
  }
  objc_release(v5);
  v12 = objc_msgSend(v4, "copy");
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v12);
}
