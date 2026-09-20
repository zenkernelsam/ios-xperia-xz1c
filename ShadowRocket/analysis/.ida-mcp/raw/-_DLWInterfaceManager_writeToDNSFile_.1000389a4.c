// -[DLWInterfaceManager writeToDNSFile] @ 0x1000389a4
void __cdecl -[DLWInterfaceManager writeToDNSFile](DLWInterfaceManager *self, SEL a2)
{
  id v3; // x20
  void *v4; // x19
  __int64 v5; // x1
  void *v6; // x20
  NSArray *v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x24
  void *i; // x25
  void *v12; // x23
  void *v13; // x23
  void *v14; // x21
  __int128 v15; // [xsp+0h] [xbp-110h] BYREF
  __int128 v16; // [xsp+10h] [xbp-100h]
  __int128 v17; // [xsp+20h] [xbp-F0h]
  __int128 v18; // [xsp+30h] [xbp-E0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "URLByAppendingPathComponent:", CFSTR("dns.conf")));
  objc_release(v3);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v5);
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager DNSServers](self, "DNSServers", 0));
  v8 = -[NSArray countByEnumeratingWithState:objects:count:](
         v7,
         "countByEnumeratingWithState:objects:count:",
         &v15,
         v19,
         16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v16;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v16 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(void **)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v12, "isPlain") )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "host"));
          objc_msgSend(v6, "addObject:", v13);
          objc_release(v13);
        }
      }
      v9 = -[NSArray countByEnumeratingWithState:objects:count:](
             v7,
             "countByEnumeratingWithState:objects:count:",
             &v15,
             v19,
             16);
    }
    while ( v9 );
  }
  objc_release(v7);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "allObjects"));
  objc_msgSend(v14, "writeToURL:atomically:", v4, 1);
  objc_release(v14);
  objc_release(v6);
  objc_release(v4);
}
