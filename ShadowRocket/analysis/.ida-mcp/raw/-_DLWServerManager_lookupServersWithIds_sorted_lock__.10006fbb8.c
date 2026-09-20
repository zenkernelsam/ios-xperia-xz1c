// -[DLWServerManager lookupServersWithIds:sorted:lock:] @ 0x10006fbb8
id __cdecl -[DLWServerManager lookupServersWithIds:sorted:lock:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        bool a4,
        bool a5)
{
  _BOOL4 v5; // w22
  _BOOL4 v6; // w20
  id v8; // x0
  void *v9; // x19
  __int64 v10; // x1
  id v11; // x23
  id v12; // x24
  void *v13; // x0
  void *v14; // x25
  __int64 v15; // x27
  void *i; // x20
  void *v17; // x26
  __int64 v18; // x0
  _BOOL4 v20; // [xsp+Ch] [xbp-124h]
  __int128 v21; // [xsp+10h] [xbp-120h] BYREF
  __int128 v22; // [xsp+20h] [xbp-110h]
  __int128 v23; // [xsp+30h] [xbp-100h]
  __int128 v24; // [xsp+40h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+50h] [xbp-E0h] BYREF

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  v9 = v8;
  if ( v8 && objc_msgSend(v8, "count") )
  {
    v20 = v6;
    if ( v5 )
      os_unfair_lock_lock(&self->_lock);
    v11 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v10);
    v21 = 0u;
    v22 = 0u;
    v23 = 0u;
    v24 = 0u;
    v12 = objc_retain(v9);
    v13 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    if ( v13 )
    {
      v14 = v13;
      v15 = *(_QWORD *)v22;
      do
      {
        for ( i = 0; i != v14; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v22 != v15 )
            objc_enumerationMutation(v12);
          v17 = *(void **)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
          v18 = objc_opt_class(&OBJC_CLASS___NSString);
          if ( (objc_opt_isKindOfClass(v17, v18) & 1) != 0 && objc_msgSend(v17, "length") )
            -[DLWServerManager _appendServers:key:](self, "_appendServers:key:", v11, v17);
        }
        v14 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
      }
      while ( v14 );
    }
    objc_release(v12);
    if ( v5 )
      os_unfair_lock_unlock(&self->_lock);
    if ( v20 )
      objc_msgSend(v11, "serversSortByPing");
  }
  else
  {
    v11 = objc_retain(__NSArray0__);
  }
  objc_release(v9);
  return objc_autoreleaseReturnValue(v11);
}
