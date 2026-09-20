// -[DLWWebKitRuntimePool acquireRuntime] @ 0x100128494
id __cdecl -[DLWWebKitRuntimePool acquireRuntime](DLWWebKitRuntimePool *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x0
  void *v5; // x21
  __int64 v6; // x23
  void *i; // x24
  void *v8; // x22
  NSMutableArray *v9; // x20
  void *v10; // x21
  unsigned __int64 v11; // x22
  DLWWebKitRuntime *v12; // x21
  NSMutableArray *v13; // x20
  id v15; // x21
  NSMutableArray *v16; // x19
  void *v17; // x21
  __int128 v18; // [xsp+0h] [xbp-110h] BYREF
  __int128 v19; // [xsp+10h] [xbp-100h]
  __int128 v20; // [xsp+20h] [xbp-F0h]
  __int128 v21; // [xsp+30h] [xbp-E0h]
  _BYTE v22[128]; // [xsp+48h] [xbp-C8h] BYREF

  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool pool](self, "pool", 0));
  v4 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v3,
         "countByEnumeratingWithState:objects:count:",
         &v18,
         v22,
         16);
  if ( v4 )
  {
    v5 = v4;
    v6 = *(_QWORD *)v19;
    while ( 2 )
    {
      for ( i = 0; i != v5; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v19 != v6 )
          objc_enumerationMutation(v3);
        v8 = *(void **)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)i);
        if ( !(unsigned int)objc_msgSend(v8, "busy") )
        {
          -[DLWWebKitRuntimePool idleTimeout](self, "idleTimeout");
          objc_msgSend(v8, "setIdleTimeout:");
          objc_msgSend(v8, "increaseRuntimeRef");
          v15 = objc_retain(v8);
          objc_release(v3);
          return objc_autoreleaseReturnValue(v15);
        }
      }
      v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v3,
             "countByEnumeratingWithState:objects:count:",
             &v18,
             v22,
             16);
      if ( v5 )
        continue;
      break;
    }
  }
  objc_release(v3);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool pool](self, "pool"));
  v10 = -[NSMutableArray count](v9, "count");
  v11 = -[DLWWebKitRuntimePool maxPoolSize](self, "maxPoolSize");
  objc_release(v9);
  if ( (unsigned __int64)v10 >= v11 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool pool](self, "pool"));
    v17 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v16, "firstObject"));
    objc_release(v16);
    objc_msgSend(v17, "increaseRuntimeRef");
    return objc_autoreleaseReturnValue(v17);
  }
  else
  {
    v12 = objc_alloc_init(&OBJC_CLASS___DLWWebKitRuntime);
    -[DLWWebKitRuntimePool idleTimeout](self, "idleTimeout");
    -[DLWWebKitRuntime setIdleTimeout:](v12, "setIdleTimeout:");
    v13 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool pool](self, "pool"));
    -[NSMutableArray addObject:](v13, "addObject:", v12);
    objc_release(v13);
    -[DLWWebKitRuntime acquireWithDelegate:](v12, "acquireWithDelegate:", self);
    return objc_autoreleaseReturnValue(v12);
  }
}
