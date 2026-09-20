// -[DLWServerManager serverNames] @ 0x10006e730
id __cdecl -[DLWServerManager serverNames](DLWServerManager *self, SEL a2)
{
  __int64 v3; // x1
  void *v4; // x20
  NSMutableArray *v5; // x21
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x25
  void *i; // x26
  void *v10; // x23
  void *v11; // x24
  void *v12; // x23
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-D8h] BYREF

  os_unfair_lock_lock(&self->_lock);
  v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v3);
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers", 0));
  v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v14,
         v18,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v15;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v15 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(void **)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)i);
        if ( ((unsigned int)objc_msgSend(v10, "isSubscribe") & 1) == 0 )
        {
          v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "title"));
          v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "uppercaseString"));
          objc_release(v11);
          if ( objc_msgSend(v12, "length") && ((unsigned int)objc_msgSend(v4, "containsObject:", v12) & 1) == 0 )
            objc_msgSend(v4, "addObject:", v12);
          objc_release(v12);
        }
      }
      v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v14,
             v18,
             16);
    }
    while ( v7 );
  }
  objc_release(v5);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v4);
}
