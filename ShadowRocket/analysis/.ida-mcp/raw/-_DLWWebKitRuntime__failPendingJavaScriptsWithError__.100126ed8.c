// -[DLWWebKitRuntime _failPendingJavaScriptsWithError:] @ 0x100126ed8
void __cdecl -[DLWWebKitRuntime _failPendingJavaScriptsWithError:](DLWWebKitRuntime *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  void *v6; // x22
  NSMutableArray *v7; // x21
  void *v8; // x22
  NSMutableArray *v9; // x20
  id v10; // x20
  void *v11; // x0
  void *v12; // x21
  __int64 v13; // x24
  void *i; // x25
  void *v15; // x22
  void *v16; // x23
  void (__fastcall **v17)(void *, _QWORD, id); // x22
  __int128 v18; // [xsp+0h] [xbp-110h] BYREF
  __int128 v19; // [xsp+10h] [xbp-100h]
  __int128 v20; // [xsp+20h] [xbp-F0h]
  __int128 v21; // [xsp+30h] [xbp-E0h]
  _BYTE v22[128]; // [xsp+48h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime pendingJavaScripts](self, "pendingJavaScripts"));
  v6 = -[NSMutableArray count](v5, "count");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime pendingJavaScripts](self, "pendingJavaScripts"));
    v8 = -[NSMutableArray copy](v7, "copy");
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime pendingJavaScripts](self, "pendingJavaScripts"));
    -[NSMutableArray removeAllObjects](v9, "removeAllObjects");
    objc_release(v9);
    v20 = 0u;
    v21 = 0u;
    v18 = 0u;
    v19 = 0u;
    v10 = objc_retain(v8);
    v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
    if ( v11 )
    {
      v12 = v11;
      v13 = *(_QWORD *)v19;
      do
      {
        for ( i = 0; i != v12; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v19 != v13 )
            objc_enumerationMutation(v10);
          v15 = *(void **)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)i);
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "completionHandler", (_QWORD)v18));
          objc_release(v16);
          if ( v16 )
          {
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "completionHandler"));
            v17[2](v17, 0, v4);
            objc_release(v17);
          }
        }
        v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
      }
      while ( v12 );
    }
    objc_release(v10);
    objc_release(v10);
  }
  objc_release(v4);
}
