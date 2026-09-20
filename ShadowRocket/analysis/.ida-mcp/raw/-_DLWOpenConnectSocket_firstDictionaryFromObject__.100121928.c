// -[DLWOpenConnectSocket firstDictionaryFromObject:] @ 0x100121928
id __cdecl -[DLWOpenConnectSocket firstDictionaryFromObject:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  id v5; // x21
  __int64 v6; // x0
  id v7; // x20
  void *v8; // x0
  void *v9; // x21
  __int64 v10; // x24
  void *v11; // x25
  void *v12; // x22
  __int64 v13; // x0
  __int128 v15; // [xsp+0h] [xbp-110h] BYREF
  __int128 v16; // [xsp+10h] [xbp-100h]
  __int128 v17; // [xsp+20h] [xbp-F0h]
  __int128 v18; // [xsp+30h] [xbp-E0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 )
  {
    v5 = objc_retain(v3);
  }
  else
  {
    v6 = objc_opt_class(&OBJC_CLASS___NSArray);
    if ( (objc_opt_isKindOfClass(v3, v6) & 1) != 0 )
    {
      v17 = 0u;
      v18 = 0u;
      v15 = 0u;
      v16 = 0u;
      v7 = objc_retain(v3);
      v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
      if ( v8 )
      {
        v9 = v8;
        v10 = *(_QWORD *)v16;
        while ( 2 )
        {
          v11 = 0;
          do
          {
            if ( *(_QWORD *)v16 != v10 )
              objc_enumerationMutation(v7);
            v12 = *(void **)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)v11);
            v13 = objc_opt_class(&OBJC_CLASS___NSDictionary);
            if ( (objc_opt_isKindOfClass(v12, v13) & 1) != 0 )
            {
              v5 = objc_retain(v12);
              objc_release(v7);
              goto LABEL_15;
            }
            v11 = (char *)v11 + 1;
          }
          while ( v9 != v11 );
          v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
          if ( v9 )
            continue;
          break;
        }
      }
      objc_release(v7);
    }
    v5 = 0;
  }
LABEL_15:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
