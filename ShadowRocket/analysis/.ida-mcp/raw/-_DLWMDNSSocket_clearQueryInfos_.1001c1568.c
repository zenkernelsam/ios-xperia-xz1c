// -[DLWMDNSSocket clearQueryInfos] @ 0x1001c1568
void __cdecl -[DLWMDNSSocket clearQueryInfos](DLWMDNSSocket *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  NSMutableDictionary *v5; // x19
  id v6; // x19
  void *v7; // x0
  void *v8; // x20
  __int64 v9; // x22
  void *i; // x23
  void *v11; // x21
  __int128 v12; // [xsp+0h] [xbp-100h] BYREF
  __int128 v13; // [xsp+10h] [xbp-F0h]
  __int128 v14; // [xsp+20h] [xbp-E0h]
  __int128 v15; // [xsp+30h] [xbp-D0h]
  _BYTE v16[128]; // [xsp+48h] [xbp-B8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v3, "allValues"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v14 = 0u;
  v15 = 0u;
  v12 = 0u;
  v13 = 0u;
  v6 = objc_retain(v4);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v13;
    do
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v13 != v9 )
          objc_enumerationMutation(v6);
        v11 = *(void **)(*((_QWORD *)&v12 + 1) + 8LL * (_QWORD)i);
        if ( objc_msgSend(v11, "serviceRef", (_QWORD)v12) )
        {
          DNSServiceRefDeallocate((DNSServiceRef)objc_msgSend(v11, "serviceRef"));
          objc_msgSend(v11, "setServiceRef:", 0);
        }
      }
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  objc_release(v6);
}
