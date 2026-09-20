// +[DLWPolicyGroup stringItemsFromObject:] @ 0x1000592ac
id __cdecl +[DLWPolicyGroup stringItemsFromObject:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  void *v5; // x20
  id v6; // x21
  void *v7; // x0
  void *v8; // x22
  __int64 v9; // x24
  void *v10; // x26
  void *v11; // x23
  __int64 v12; // x0
  void *v13; // x23
  id v14; // x21
  __int128 v16; // [xsp+0h] [xbp-120h] BYREF
  __int128 v17; // [xsp+10h] [xbp-110h]
  __int128 v18; // [xsp+20h] [xbp-100h]
  __int128 v19; // [xsp+30h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    v16 = 0u;
    v17 = 0u;
    v18 = 0u;
    v19 = 0u;
    v6 = objc_retain(v3);
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v17;
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v17 != v9 )
            objc_enumerationMutation(v6);
          v11 = *(void **)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)v10);
          v12 = objc_opt_class(&OBJC_CLASS___NSString);
          if ( (objc_opt_isKindOfClass(v11, v12) & 1) != 0 )
          {
            v13 = objc_msgSend(v11, "copy", (_QWORD)v16);
            objc_msgSend(v5, "addObject:", v13);
            objc_release(v13);
          }
          v10 = (char *)v10 + 1;
        }
        while ( v8 != v10 );
        v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
      }
      while ( v8 );
    }
    objc_release(v6);
    v14 = objc_msgSend(v5, "copy");
    objc_release(v5);
  }
  else
  {
    v14 = objc_retain(__NSArray0__);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v14);
}
