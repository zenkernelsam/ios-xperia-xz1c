// -[DLWConfigReader reorderObjects:] @ 0x100107184
void __cdecl -[DLWConfigReader reorderObjects:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x19
  NSLock *v5; // x21
  FMDatabase *v6; // x21
  void *v7; // x0
  void *v8; // x25
  __int64 v9; // x19
  void *v10; // x21
  void *v11; // x26
  FMDatabase *v12; // x27
  void *v13; // x28
  void *v14; // x26
  FMDatabase *v15; // x21
  NSLock *v16; // x20
  id v17; // [xsp+10h] [xbp-130h]
  id obj; // [xsp+18h] [xbp-128h]
  __int128 v19; // [xsp+20h] [xbp-120h] BYREF
  __int128 v20; // [xsp+30h] [xbp-110h]
  __int128 v21; // [xsp+40h] [xbp-100h]
  __int128 v22; // [xsp+50h] [xbp-F0h]
  _BYTE v23[128]; // [xsp+60h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
    -[NSLock lock](v5, "lock");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
    -[FMDatabase open](v6, "open");
    objc_release(v6);
    v21 = 0u;
    v22 = 0u;
    v19 = 0u;
    v20 = 0u;
    v17 = v4;
    obj = objc_retain(v4);
    v7 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v20;
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v20 != v9 )
            objc_enumerationMutation(obj);
          v11 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)v10);
          v12 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "objectForKeyedSubscript:", CFSTR("created")));
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "objectForKeyedSubscript:", CFSTR("id")));
          -[FMDatabase executeUpdate:](
            v12,
            "executeUpdate:",
            CFSTR("UPDATE config SET created = ? WHERE docid = ?"),
            v13,
            v14);
          objc_release(v14);
          objc_release(v13);
          objc_release(v12);
          v10 = (char *)v10 + 1;
        }
        while ( v8 != v10 );
        v8 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
      }
      while ( v8 );
    }
    objc_release(obj);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
    -[FMDatabase close](v15, "close");
    objc_release(v15);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
    -[NSLock unlock](v16, "unlock");
    objc_release(v16);
    v4 = v17;
  }
  objc_release(v4);
}
