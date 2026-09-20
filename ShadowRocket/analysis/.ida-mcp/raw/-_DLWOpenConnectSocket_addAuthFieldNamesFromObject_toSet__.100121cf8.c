// -[DLWOpenConnectSocket addAuthFieldNamesFromObject:toSet:] @ 0x100121cf8
void __cdecl -[DLWOpenConnectSocket addAuthFieldNamesFromObject:toSet:](
        DLWOpenConnectSocket *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  __int64 v8; // x0
  void *v9; // x21
  __int64 v10; // x0
  void *v11; // x0
  __int64 v12; // x0
  id v13; // x22
  void *v14; // x0
  void *v15; // x23
  __int64 v16; // x24
  void *v17; // x25
  __int128 v18; // [xsp+0h] [xbp-110h] BYREF
  __int128 v19; // [xsp+10h] [xbp-100h]
  __int128 v20; // [xsp+20h] [xbp-F0h]
  __int128 v21; // [xsp+30h] [xbp-E0h]
  _BYTE v22[128]; // [xsp+48h] [xbp-C8h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v6, v8) & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("name")));
    v10 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v9, v10) & 1) != 0 && objc_msgSend(v9, "length") )
      objc_msgSend(v7, "addObject:", v9);
    v11 = v9;
LABEL_15:
    objc_release(v11);
    goto LABEL_16;
  }
  v12 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v6, v12) & 1) != 0 )
  {
    v20 = 0u;
    v21 = 0u;
    v18 = 0u;
    v19 = 0u;
    v13 = objc_retain(v6);
    v14 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
    if ( v14 )
    {
      v15 = v14;
      v16 = *(_QWORD *)v19;
      do
      {
        v17 = 0;
        do
        {
          if ( *(_QWORD *)v19 != v16 )
            objc_enumerationMutation(v13);
          -[DLWOpenConnectSocket addAuthFieldNamesFromObject:toSet:](
            self,
            "addAuthFieldNamesFromObject:toSet:",
            *(_QWORD *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v17),
            v7,
            (_QWORD)v18);
          v17 = (char *)v17 + 1;
        }
        while ( v15 != v17 );
        v15 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
      }
      while ( v15 );
    }
    v11 = v13;
    goto LABEL_15;
  }
LABEL_16:
  objc_release(v7);
  objc_release(v6);
}
