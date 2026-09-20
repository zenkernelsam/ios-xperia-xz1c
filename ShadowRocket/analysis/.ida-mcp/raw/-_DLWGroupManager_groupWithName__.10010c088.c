// -[DLWGroupManager groupWithName:] @ 0x10010c088
id __cdecl -[DLWGroupManager groupWithName:](DLWGroupManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x20
  id v6; // x21
  __int64 v7; // x26
  void *i; // x27
  void *v9; // x23
  void *v10; // x22
  void *v11; // x24
  void *v12; // x25
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups", 0));
  v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v14,
         v18,
         16);
  if ( v6 )
  {
    v7 = *(_QWORD *)v15;
    while ( 2 )
    {
      for ( i = 0; i != v6; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v15 != v7 )
          objc_enumerationMutation(v5);
        v9 = *(void **)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)i);
        v10 = objc_autoreleasePoolPush();
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "name"));
        v12 = objc_msgSend(v11, "caseInsensitiveCompare:", v4);
        objc_release(v11);
        if ( !v12 )
        {
          v6 = objc_retain(v9);
          objc_autoreleasePoolPop(v10);
          goto LABEL_11;
        }
        objc_autoreleasePoolPop(v10);
      }
      v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v14,
             v18,
             16);
      if ( v6 )
        continue;
      break;
    }
  }
LABEL_11:
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
