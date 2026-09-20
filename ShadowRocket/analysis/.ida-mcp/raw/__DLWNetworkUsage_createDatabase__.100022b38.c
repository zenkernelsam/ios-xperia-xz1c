// +[DLWNetworkUsage createDatabase:] @ 0x100022b38
bool __cdecl +[DLWNetworkUsage createDatabase:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  bool v5; // w21
  unsigned int v6; // w0
  char v7; // w20
  const __CFString *v8; // x22
  DLWLogger *v9; // x23
  NSArray *v10; // x22
  void *v11; // x0
  void *v12; // x24
  __int64 v13; // x21
  void *i; // x28
  __int64 v15; // x27
  NSString *v16; // x26
  unsigned int v17; // w25
  const __CFString *v18; // x25
  DLWLogger *v19; // x26
  bool v21; // [xsp+14h] [xbp-13Ch]
  void *v22; // [xsp+18h] [xbp-138h]
  __int128 v23; // [xsp+20h] [xbp-130h] BYREF
  __int128 v24; // [xsp+30h] [xbp-120h]
  __int128 v25; // [xsp+40h] [xbp-110h]
  __int128 v26; // [xsp+50h] [xbp-100h]
  _BYTE v27[128]; // [xsp+60h] [xbp-F0h] BYREF
  _QWORD v28[2]; // [xsp+E0h] [xbp-70h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(
         objc_msgSend(
           v3,
           "executeQuery:",
           CFSTR("SELECT count(*) AS count FROM sqlite_master WHERE type='table' AND name='statistics'")));
  if ( (unsigned int)objc_msgSend(v4, "next") && (unsigned int)objc_msgSend(v4, "intForColumn:", CFSTR("count")) == 1 )
  {
    objc_msgSend(v4, "close");
    v5 = 1;
  }
  else
  {
    v22 = v4;
    objc_msgSend(v4, "close");
    v6 = (unsigned int)objc_msgSend(
                         v3,
                         "executeUpdate:",
                         CFSTR("CREATE TABLE IF NOT EXISTS statistics (wifi_bytes  INTEGER DEFAULT 0,wwan_bytes  INTEGER DEFAULT 0,reject_reqs INTEGER DEFAULT 0,direct_reqs INTEGER DEFAULT 0,proxy_reqs INTEGER DEFAULT 0,direct_in_bytes INTEGER DEFAULT 0,proxy_in_bytes INTEGER DEFAULT 0,direct_out_bytes INTEGER DEFAULT 0,proxy_out_bytes INTEGER DEFAULT 0,start_time INTEGER DEFAULT 0,end_time INTEGER DEFAULT 0);"));
    v7 = v6;
    if ( byte_100804E10 == 1 )
    {
      if ( v6 )
        v8 = CFSTR("statistics manager create table success");
      else
        v8 = CFSTR("statistics manager create table failed");
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v9, "log:format:", 3, v8);
      objc_release(v9);
    }
    v21 = v7;
    v28[0] = CFSTR("start_time");
    v28[1] = CFSTR("end_time");
    v23 = 0u;
    v24 = 0u;
    v25 = 0u;
    v26 = 0u;
    v10 = objc_retain(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v28, 2)));
    v11 = -[NSArray countByEnumeratingWithState:objects:count:](
            v10,
            "countByEnumeratingWithState:objects:count:",
            &v23,
            v27,
            16);
    if ( v11 )
    {
      v12 = v11;
      v13 = *(_QWORD *)v24;
      do
      {
        for ( i = 0; i != v12; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v24 != v13 )
            objc_enumerationMutation(v10);
          v15 = *(_QWORD *)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)i);
          v16 = objc_retainAutoreleasedReturnValue(
                  +[NSString stringWithFormat:](
                    &OBJC_CLASS___NSString,
                    "stringWithFormat:",
                    CFSTR("CREATE INDEX IF NOT EXISTS %@_idx ON statistics(%@);"),
                    v15,
                    v15));
          v17 = (unsigned int)objc_msgSend(v3, "executeUpdate:", v16);
          objc_release(v16);
          if ( byte_100804E10 == 1 )
          {
            if ( v17 )
              v18 = CFSTR("statistics manager create %@_idx success");
            else
              v18 = CFSTR("statistics manager create %@_idx failed");
            v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](v19, "log:format:", 3, v18, v15);
            objc_release(v19);
          }
        }
        v12 = -[NSArray countByEnumeratingWithState:objects:count:](
                v10,
                "countByEnumeratingWithState:objects:count:",
                &v23,
                v27,
                16);
      }
      while ( v12 );
    }
    objc_release(v10);
    objc_release(v10);
    v4 = v22;
    v5 = v21;
  }
  objc_release(v4);
  objc_release(v3);
  return v5;
}
