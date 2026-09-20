// -[DLWAnyTLSPadding parseRawScheme:] @ 0x100048544
id __cdecl -[DLWAnyTLSPadding parseRawScheme:](DLWAnyTLSPadding *self, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  void *v5; // x21
  void *v6; // x0
  void *v7; // x23
  __int64 v8; // x27
  void *i; // x28
  void *v10; // x24
  void *v11; // x25
  void *v12; // x26
  id v13; // x22
  __int128 v15; // [xsp+0h] [xbp-120h] BYREF
  __int128 v16; // [xsp+10h] [xbp-110h]
  __int128 v17; // [xsp+20h] [xbp-100h]
  __int128 v18; // [xsp+30h] [xbp-F0h]
  _BYTE v19[128]; // [xsp+40h] [xbp-E0h] BYREF

  v3 = objc_retain(a3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "componentsSeparatedByString:", CFSTR("\n")));
    v15 = 0u;
    v16 = 0u;
    v17 = 0u;
    v18 = 0u;
    v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    if ( v6 )
    {
      v7 = v6;
      v8 = *(_QWORD *)v16;
      do
      {
        for ( i = 0; i != v7; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v16 != v8 )
            objc_enumerationMutation(v5);
          v10 = objc_retainAutoreleasedReturnValue(
                  objc_msgSend(
                    *(id *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i),
                    "componentsSeparatedByString:",
                    CFSTR("=")));
          if ( objc_msgSend(v10, "count") == (void *)2 )
          {
            v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndexedSubscript:", 1));
            v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndexedSubscript:", 0));
            objc_msgSend(v4, "setObject:forKeyedSubscript:", v11, v12);
            objc_release(v12);
            objc_release(v11);
          }
          objc_release(v10);
        }
        v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
      }
      while ( v7 );
    }
    v13 = objc_msgSend(v4, "copy");
    objc_release(v5);
    objc_release(v4);
  }
  else
  {
    v13 = objc_retain(__NSDictionary0__);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v13);
}
