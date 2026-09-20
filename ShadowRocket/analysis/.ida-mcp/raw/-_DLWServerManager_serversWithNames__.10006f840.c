// -[DLWServerManager serversWithNames:] @ 0x10006f840
id __cdecl -[DLWServerManager serversWithNames:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  __int64 v6; // x1
  id v7; // x21
  id v8; // x22
  void *v9; // x0
  void *v10; // x23
  __int64 v11; // x25
  void *v12; // x27
  void *v13; // x24
  __int64 v14; // x0
  void *v15; // x24
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 && objc_msgSend(v4, "count") )
  {
    os_unfair_lock_lock(&self->_lock);
    v7 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
    v17 = 0u;
    v18 = 0u;
    v19 = 0u;
    v20 = 0u;
    v8 = objc_retain(v5);
    v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v18;
      do
      {
        v12 = 0;
        do
        {
          if ( *(_QWORD *)v18 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)v12);
          v14 = objc_opt_class(&OBJC_CLASS___NSString);
          if ( (objc_opt_isKindOfClass(v13, v14) & 1) != 0 && objc_msgSend(v13, "length", (_QWORD)v17) )
          {
            v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "uppercaseString"));
            -[DLWServerManager _appendServers:key:](self, "_appendServers:key:", v7, v15);
            objc_release(v15);
          }
          v12 = (char *)v12 + 1;
        }
        while ( v10 != v12 );
        v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
      }
      while ( v10 );
    }
    objc_release(v8);
    os_unfair_lock_unlock(&self->_lock);
  }
  else
  {
    v7 = objc_retain(__NSArray0__);
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
