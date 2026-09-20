// -[DLWDNSCryptSocket flushQueuedQueries] @ 0x10007d804 size=0x208
void __cdecl -[DLWDNSCryptSocket flushQueuedQueries](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDNSCryptSession *v3; // x20
  NSMutableDictionary *v4; // x21
  void *v5; // x22
  NSMutableDictionary *v6; // x20
  void *v7; // x21
  __int64 v8; // x1
  void *v9; // x20
  id v10; // x20
  void *v11; // x0
  void *v12; // x21
  __int64 v13; // x23
  void *v14; // x24
  void *v15; // x22
  __int128 v16; // [xsp+0h] [xbp-110h] BYREF
  __int128 v17; // [xsp+10h] [xbp-100h]
  __int128 v18; // [xsp+20h] [xbp-F0h]
  __int128 v19; // [xsp+30h] [xbp-E0h]
  _BYTE v20[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
  if ( -[DLWDNSCryptSession isReady](v3, "isReady")
    && !-[DLWDNSCryptSocket fetchingCertificate](self, "fetchingCertificate") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
    v5 = -[NSMutableDictionary count](v4, "count");
    objc_release(v4);
    objc_release(v3);
    if ( v5 )
    {
      -[DLWDNSCryptSocket pruneQueuedQueriesAtTime:](self, "pruneQueuedQueriesAtTime:", CFAbsoluteTimeGetCurrent());
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
      v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v6, "allValues"));
      objc_release(v6);
      v9 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v8);
      -[DLWDNSCryptSocket setQueuedQueries:](self, "setQueuedQueries:", v9);
      objc_release(v9);
      v18 = 0u;
      v19 = 0u;
      v16 = 0u;
      v17 = 0u;
      v10 = objc_retain(v7);
      v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
      if ( v11 )
      {
        v12 = v11;
        v13 = *(_QWORD *)v17;
        do
        {
          v14 = 0;
          do
          {
            if ( *(_QWORD *)v17 != v13 )
              objc_enumerationMutation(v10);
            v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)v14), "query", (_QWORD)v16));
            -[DLWDNSCryptSocket sendQuery:](self, "sendQuery:", v15);
            objc_release(v15);
            v14 = (char *)v14 + 1;
          }
          while ( v12 != v14 );
          v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
        }
        while ( v12 );
      }
      objc_release(v10);
      objc_release(v10);
    }
  }
  else
  {
    objc_release(v3);
  }
}