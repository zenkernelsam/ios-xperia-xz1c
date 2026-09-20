// -[DLWRuleManager tunExcludedRoutes] @ 0x10008eb90
id __cdecl -[DLWRuleManager tunExcludedRoutes](DLWRuleManager *self, SEL a2)
{
  void *v3; // x19
  NSDictionary *v4; // x21
  NSArray *v5; // x21
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x26
  void *v9; // x27
  __int64 v10; // x23
  NSDictionary *v11; // x24
  id v12; // x23
  __int64 v13; // x0
  void *v14; // x20
  __int128 v16; // [xsp+0h] [xbp-130h] BYREF
  __int128 v17; // [xsp+10h] [xbp-120h]
  __int128 v18; // [xsp+20h] [xbp-110h]
  __int128 v19; // [xsp+30h] [xbp-100h]
  _BYTE v20[128]; // [xsp+48h] [xbp-E8h] BYREF
  _QWORD v21[2]; // [xsp+C8h] [xbp-68h] BYREF

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager general](self, "general"));
  objc_release(v4);
  if ( v4 )
  {
    v21[0] = CFSTR("tun-excluded-routes");
    v21[1] = CFSTR("bypass-tun");
    v16 = 0u;
    v17 = 0u;
    v18 = 0u;
    v19 = 0u;
    v5 = objc_retain(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v21, 2)));
    v6 = -[NSArray countByEnumeratingWithState:objects:count:](
           v5,
           "countByEnumeratingWithState:objects:count:",
           &v16,
           v20,
           16);
    if ( v6 )
    {
      v7 = v6;
      v8 = *(_QWORD *)v17;
      do
      {
        v9 = 0;
        do
        {
          if ( *(_QWORD *)v17 != v8 )
            objc_enumerationMutation(v5);
          v10 = *(_QWORD *)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)v9);
          v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager general](self, "general", (_QWORD)v16));
          v12 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v10));
          objc_release(v11);
          if ( v12 )
          {
            v13 = objc_opt_class(&OBJC_CLASS___NSArray);
            if ( (objc_opt_isKindOfClass(v12, v13) & 1) != 0 )
            {
              if ( objc_msgSend(v12, "count") )
                objc_msgSend(v3, "addObjectsFromArray:", v12);
            }
          }
          objc_release(v12);
          v9 = (char *)v9 + 1;
        }
        while ( v7 != v9 );
        v7 = -[NSArray countByEnumeratingWithState:objects:count:](
               v5,
               "countByEnumeratingWithState:objects:count:",
               &v16,
               v20,
               16);
      }
      while ( v7 );
    }
    objc_release(v5);
    objc_release(v5);
  }
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "allObjects", (_QWORD)v16));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v14);
}
