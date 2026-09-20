// -[DLWServerManager _appendServers:key:] @ 0x10006f5a0
void __cdecl -[DLWServerManager _appendServers:key:](DLWServerManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSMutableDictionary *v8; // x23
  void *v9; // x21
  __int64 v10; // x0
  __int64 v11; // x1
  void *v12; // x22
  NSUUID *v13; // x23
  NSString *v14; // x24
  void *v15; // x0
  __int64 v16; // x0
  void *v17; // x23
  void *v18; // x24
  id v19; // x23
  void *v20; // x0
  void *v21; // x24
  __int64 v22; // x26
  void *v23; // x28
  void *v24; // x25
  __int64 v25; // x0
  __int128 v26; // [xsp+0h] [xbp-120h] BYREF
  __int128 v27; // [xsp+10h] [xbp-110h]
  __int128 v28; // [xsp+20h] [xbp-100h]
  __int128 v29; // [xsp+30h] [xbp-F0h]
  _BYTE v30[128]; // [xsp+40h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( objc_msgSend(v7, "length") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v7));
    objc_release(v8);
    if ( v9 )
    {
      v10 = objc_opt_class(&OBJC_CLASS___DLWServer);
      if ( (objc_opt_isKindOfClass(v9, v10) & 1) != 0 )
      {
        objc_msgSend(v6, "addObject:", v9);
LABEL_20:
        objc_release(v9);
        goto LABEL_21;
      }
      v16 = objc_opt_class(&OBJC_CLASS___DLWGroup);
      if ( (objc_opt_isKindOfClass(v9, v16) & 1) == 0 )
        goto LABEL_20;
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "items"));
      v18 = objc_msgSend(v17, "copy");
      objc_release(v17);
      v28 = 0u;
      v29 = 0u;
      v26 = 0u;
      v27 = 0u;
      v19 = objc_retain(v18);
      v20 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
      if ( v20 )
      {
        v21 = v20;
        v22 = *(_QWORD *)v27;
        do
        {
          v23 = 0;
          do
          {
            if ( *(_QWORD *)v27 != v22 )
              objc_enumerationMutation(v19);
            v24 = *(void **)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)v23);
            v25 = objc_opt_class(&OBJC_CLASS___NSString);
            if ( (objc_opt_isKindOfClass(v24, v25) & 1) != 0 && objc_msgSend(v24, "length", (_QWORD)v26) )
              -[DLWServerManager _appendServers:key:](self, "_appendServers:key:", v6, v24);
            v23 = (char *)v23 + 1;
          }
          while ( v21 != v23 );
          v21 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
        }
        while ( v21 );
      }
      objc_release(v19);
      v15 = v19;
    }
    else
    {
      if ( !(unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DIRECT")) )
        goto LABEL_20;
      v12 = (void *)objc_opt_new(&OBJC_CLASS___DLWServer, v11);
      v13 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
      v14 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v13, "UUIDString"));
      objc_msgSend(v12, "setUuid:", v14);
      objc_release(v14);
      objc_release(v13);
      objc_msgSend(v12, "setTitle:", v7);
      objc_msgSend(v6, "addObject:", v12);
      v15 = v12;
    }
    objc_release(v15);
    goto LABEL_20;
  }
LABEL_21:
  objc_release(v7);
  objc_release(v6);
}
