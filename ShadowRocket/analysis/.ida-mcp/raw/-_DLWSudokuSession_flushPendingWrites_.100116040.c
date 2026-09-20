// -[DLWSudokuSession flushPendingWrites] @ 0x100116040 size=0x170
void __cdecl -[DLWSudokuSession flushPendingWrites](DLWSudokuSession *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x21
  NSMutableArray *v5; // x20
  id v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x24
  void *i; // x25
  void *v11; // x22
  void *v12; // x23
  __int128 v13; // [xsp+0h] [xbp-110h] BYREF
  __int128 v14; // [xsp+10h] [xbp-100h]
  __int128 v15; // [xsp+20h] [xbp-F0h]
  __int128 v16; // [xsp+30h] [xbp-E0h]
  _BYTE v17[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession pendingWrites](self, "pendingWrites"));
  v4 = -[NSMutableArray copy](v3, "copy");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession pendingWrites](self, "pendingWrites"));
  -[NSMutableArray removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v15 = 0u;
  v16 = 0u;
  v13 = 0u;
  v14 = 0u;
  v6 = objc_retain(v4);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v14;
    do
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v14 != v9 )
          objc_enumerationMutation(v6);
        v11 = *(void **)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)i);
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "data", (_QWORD)v13));
        -[DLWSudokuSession writeMuxPlaintext:tag:](self, "writeMuxPlaintext:tag:", v12, objc_msgSend(v11, "tag"));
        objc_release(v12);
      }
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  objc_release(v6);
}