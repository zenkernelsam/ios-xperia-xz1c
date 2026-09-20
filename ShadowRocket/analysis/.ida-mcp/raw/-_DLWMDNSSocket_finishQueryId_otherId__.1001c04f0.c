// -[DLWMDNSSocket finishQueryId:otherId:] @ 0x1001c04f0
void __cdecl -[DLWMDNSSocket finishQueryId:otherId:](
        DLWMDNSSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4)
{
  int v4; // w19
  int v5; // w20
  NSMutableDictionary *v7; // x22
  void *v8; // x23
  id v9; // x22
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x25
  void *i; // x26
  void *v14; // x24
  __int128 v15; // [xsp+0h] [xbp-120h] BYREF
  __int128 v16; // [xsp+10h] [xbp-110h]
  __int128 v17; // [xsp+20h] [xbp-100h]
  __int128 v18; // [xsp+30h] [xbp-F0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = a4;
  v5 = a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v7, "allValues"));
  objc_release(v7);
  v17 = 0u;
  v18 = 0u;
  v15 = 0u;
  v16 = 0u;
  v9 = objc_retain(v8);
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v16;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v16 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(void **)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v14, "queryId", (_QWORD)v15) == v5
          || (unsigned int)objc_msgSend(v14, "queryId") == v4 )
        {
          -[DLWMDNSSocket removeQueryInfoForServiceRef:](
            self,
            "removeQueryInfoForServiceRef:",
            objc_msgSend(v14, "serviceRef"));
        }
      }
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  objc_release(v9);
}
