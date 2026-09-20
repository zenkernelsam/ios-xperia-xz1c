// -[DLWMDNSSocket flushQueryId:otherId:] @ 0x1001c0360
void __cdecl -[DLWMDNSSocket flushQueryId:otherId:](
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
  __int64 v12; // x27
  void *i; // x28
  void *v14; // x24
  void *v15; // x25
  void *v16; // x26
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+40h] [xbp-E0h] BYREF

  v4 = a4;
  v5 = a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v7, "allValues"));
  objc_release(v7);
  v19 = 0u;
  v20 = 0u;
  v17 = 0u;
  v18 = 0u;
  v9 = objc_retain(v8);
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v18;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v18 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v14, "queryId", (_QWORD)v17) == v5
          || (unsigned int)objc_msgSend(v14, "queryId") == v4 )
        {
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "answerRecords"));
          v16 = objc_msgSend(v15, "count");
          objc_release(v15);
          if ( v16 )
            -[DLWMDNSSocket sendResponseForServiceRef:](
              self,
              "sendResponseForServiceRef:",
              objc_msgSend(v14, "serviceRef"));
        }
      }
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  objc_release(v9);
}
