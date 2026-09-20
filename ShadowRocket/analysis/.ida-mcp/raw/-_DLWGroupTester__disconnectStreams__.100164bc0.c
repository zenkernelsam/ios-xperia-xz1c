// -[DLWGroupTester _disconnectStreams:] @ 0x100164bc0
void __cdecl -[DLWGroupTester _disconnectStreams:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x19
  DLWGroupTester *v5; // x20
  void *v6; // x21
  void *v7; // x0
  void *v8; // x22
  __int64 v9; // x23
  void *v10; // x24
  __int128 v11; // [xsp+0h] [xbp-110h] BYREF
  __int128 v12; // [xsp+10h] [xbp-100h]
  __int128 v13; // [xsp+20h] [xbp-F0h]
  __int128 v14; // [xsp+30h] [xbp-E0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "count") )
  {
    v5 = objc_retain(self);
    v11 = 0u;
    v12 = 0u;
    v13 = 0u;
    v14 = 0u;
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "allValues", 0));
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v12;
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v12 != v9 )
            objc_enumerationMutation(v6);
          objc_msgSend(*(id *)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)v10), "disconnect");
          v10 = (char *)v10 + 1;
        }
        while ( v8 != v10 );
        v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
      }
      while ( v8 );
    }
    objc_release(v6);
    objc_opt_class(v5);
    objc_release(v5);
  }
  objc_release(v4);
}
