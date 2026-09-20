// -[DLWLogicalRule urls] @ 0x100174dcc
id __cdecl -[DLWLogicalRule urls](DLWLogicalRule *self, SEL a2)
{
  void *v3; // x19
  NSArray *v4; // x21
  void *v5; // x0
  void *v6; // x22
  __int64 v7; // x24
  void *v8; // x25
  void *v9; // x23
  unsigned int v10; // w0
  void *v11; // x23
  __int128 v13; // [xsp+0h] [xbp-110h] BYREF
  __int128 v14; // [xsp+10h] [xbp-100h]
  __int128 v15; // [xsp+20h] [xbp-F0h]
  __int128 v16; // [xsp+30h] [xbp-E0h]
  _BYTE v17[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, a2);
  v13 = 0u;
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments", 0));
  v5 = -[NSArray countByEnumeratingWithState:objects:count:](
         v4,
         "countByEnumeratingWithState:objects:count:",
         &v13,
         v17,
         16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v14;
    do
    {
      v8 = 0;
      do
      {
        if ( *(_QWORD *)v14 != v7 )
          objc_enumerationMutation(v4);
        v9 = *(void **)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)v8);
        v10 = -[DLWLogicalRule operator](self, "operator");
        if ( v10 - 20 >= 3 )
        {
          if ( v10 - 23 <= 1 )
            objc_msgSend(v3, "addObject:", v9);
        }
        else
        {
          v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "urls"));
          if ( objc_msgSend(v11, "count") )
            objc_msgSend(v3, "addObjectsFromArray:", v11);
          objc_release(v11);
        }
        v8 = (char *)v8 + 1;
      }
      while ( v6 != v8 );
      v6 = -[NSArray countByEnumeratingWithState:objects:count:](
             v4,
             "countByEnumeratingWithState:objects:count:",
             &v13,
             v17,
             16);
    }
    while ( v6 );
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v3);
}
