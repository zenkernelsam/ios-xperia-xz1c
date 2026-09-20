// -[DLWServerManager serversWithRegex:] @ 0x1000731ec
id __cdecl -[DLWServerManager serversWithRegex:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x21
  __int64 v6; // x1
  void *v7; // x20
  id v8; // x21
  void *v9; // x0
  void *v10; // x22
  __int64 v11; // x26
  void *i; // x28
  void *v13; // x23
  void *v14; // x25
  void *v15; // x24
  void *v16; // x25
  void *v17; // x24
  __int128 v19; // [xsp+0h] [xbp-120h] BYREF
  __int128 v20; // [xsp+10h] [xbp-110h]
  __int128 v21; // [xsp+20h] [xbp-100h]
  __int128 v22; // [xsp+30h] [xbp-F0h]
  _BYTE v23[128]; // [xsp+40h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager all](self, "all"));
  v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v22 = 0u;
  v8 = objc_retain(v5);
  v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
  if ( v9 )
  {
    v10 = v9;
    v11 = *(_QWORD *)v20;
    do
    {
      for ( i = 0; i != v10; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v20 != v11 )
          objc_enumerationMutation(v8);
        v13 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i);
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "title", (_QWORD)v19));
        v15 = objc_msgSend(v14, "length");
        objc_release(v14);
        if ( v15 )
        {
          if ( ((unsigned int)objc_msgSend(v13, "isSubscribe") & 1) == 0 )
          {
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "title"));
            v17 = objc_msgSend(v4, "rangeOfFirstMatchInString:options:range:", v16, 0, 0, v15);
            objc_release(v16);
            if ( v17 != (void *)0x7FFFFFFFFFFFFFFFLL
              && ((unsigned int)objc_msgSend(v7, "containsObject:", v13) & 1) == 0 )
            {
              objc_msgSend(v7, "addObject:", v13);
            }
          }
        }
      }
      v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
    }
    while ( v10 );
  }
  objc_release(v8);
  objc_release(v8);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
