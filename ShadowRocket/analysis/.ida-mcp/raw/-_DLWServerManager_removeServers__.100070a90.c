// -[DLWServerManager removeServers:] @ 0x100070a90
void __cdecl -[DLWServerManager removeServers:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWSentinel *v5; // x21
  __int64 v6; // x1
  void *v7; // x21
  void *v8; // x22
  id v9; // x20
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x26
  void *i; // x27
  void *v14; // x24
  void *v15; // x25
  void *v16; // x24
  NSMutableArray *v17; // x23
  id v18; // x21
  id v19; // x22
  void **v20; // [xsp+0h] [xbp-150h] BYREF
  __int64 v21; // [xsp+8h] [xbp-148h]
  __int64 (__fastcall *v22)(int, id); // [xsp+10h] [xbp-140h]
  void *v23; // [xsp+18h] [xbp-138h]
  id v24; // [xsp+20h] [xbp-130h]
  id v25; // [xsp+28h] [xbp-128h]
  __int128 v26; // [xsp+30h] [xbp-120h] BYREF
  __int128 v27; // [xsp+40h] [xbp-110h]
  __int128 v28; // [xsp+50h] [xbp-100h]
  __int128 v29; // [xsp+60h] [xbp-F0h]
  _BYTE v30[128]; // [xsp+78h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v5, "increase");
  objc_release(v5);
  v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v6);
  v8 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
  v26 = 0u;
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  v9 = objc_retain(v4);
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v27;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v27 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(void **)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)i);
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "uuid"));
        objc_msgSend(v8, "addObject:", v15);
        objc_release(v15);
        if ( (unsigned int)objc_msgSend(v14, "isSubscribe") )
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "host"));
          objc_msgSend(v8, "addObject:", v16);
          objc_release(v16);
        }
      }
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v20 = _NSConcreteStackBlock;
  v21 = 3254779904LL;
  v22 = sub_100070D00;
  v23 = &unk_100719E98;
  v24 = v8;
  v18 = objc_retain(v7);
  v25 = v18;
  v19 = objc_retain(v8);
  -[NSMutableArray enumerateObjectsUsingBlock:](v17, "enumerateObjectsUsingBlock:", &v20);
  objc_release(v17);
  if ( objc_msgSend(v18, "count", v20, v21, v22, v23) )
    -[DLWServerManager _removeServersAtIndexes:](self, "_removeServersAtIndexes:", v18);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v25);
  objc_release(v24);
  objc_release(v19);
  objc_release(v18);
  objc_release(v9);
}
