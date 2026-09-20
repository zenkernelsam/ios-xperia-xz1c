// -[DLWServerManager _currentServer] @ 0x10006e580
id __cdecl -[DLWServerManager _currentServer](DLWServerManager *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  id v4; // x20
  __int64 v5; // x0
  NSMutableArray *v6; // x19
  __int64 v7; // x23
  __int64 v8; // x24
  void *v9; // x21
  id v10; // x0
  __int128 v12; // [xsp+0h] [xbp-110h] BYREF
  __int128 v13; // [xsp+10h] [xbp-100h]
  __int128 v14; // [xsp+20h] [xbp-F0h]
  __int128 v15; // [xsp+30h] [xbp-E0h]
  _BYTE v16[128]; // [xsp+48h] [xbp-C8h] BYREF

  if ( objc_msgSend((id)qword_100801478, "length") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", qword_100801478));
    objc_release(v3);
    v5 = objc_opt_class(&OBJC_CLASS___DLWServer);
    if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 && !(unsigned int)objc_msgSend(v4, "isSubscribe") )
      return objc_autoreleaseReturnValue(v4);
    objc_release(v4);
  }
  v14 = 0u;
  v15 = 0u;
  v12 = 0u;
  v13 = 0u;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers", 0));
  v4 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v6,
         "countByEnumeratingWithState:objects:count:",
         &v12,
         v16,
         16);
  if ( v4 )
  {
    v7 = *(_QWORD *)v13;
LABEL_7:
    v8 = 0;
    while ( 1 )
    {
      if ( *(_QWORD *)v13 != v7 )
        objc_enumerationMutation(v6);
      v9 = *(void **)(*((_QWORD *)&v12 + 1) + 8 * v8);
      if ( !(unsigned int)objc_msgSend(v9, "isSubscribe") )
        break;
      if ( v4 == (id)++v8 )
      {
        v4 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v6,
               "countByEnumeratingWithState:objects:count:",
               &v12,
               v16,
               16);
        if ( v4 )
          goto LABEL_7;
        goto LABEL_16;
      }
    }
    v4 = objc_retain(v9);
    objc_release(v6);
    if ( !v4 )
      return objc_autoreleaseReturnValue(v4);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    v6 = (NSMutableArray *)qword_100801478;
    qword_100801478 = (__int64)v10;
  }
LABEL_16:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v4);
}
