// -[DLWServerManager saveWidgetServers] @ 0x100074578
void __cdecl -[DLWServerManager saveWidgetServers](DLWServerManager *self, SEL a2)
{
  void *v3; // x0
  __int64 v4; // x1
  id v5; // x19
  void *v6; // x21
  void *v7; // x20
  NSMutableArray *v8; // x21
  id v9; // x22
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x25
  void *i; // x26
  void *v14; // x24
  __int128 v15; // [xsp+0h] [xbp-120h] BYREF
  __int128 v16; // [xsp+10h] [xbp-110h]
  __int128 v17; // [xsp+20h] [xbp-100h]
  __int128 v18; // [xsp+30h] [xbp-F0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = -[DLWServerManager setWidgetServersChanged:](self, "setWidgetServersChanged:", 0);
  v5 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v3, v4));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "path"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "stringByAppendingPathComponent:", CFSTR("DLWWidgetManager")));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 15));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServerManager widgetServers](self, "widgetServers"));
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v16;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v16 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(void **)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v14, "isSelected") )
        {
          -[NSMutableArray insertObject:atIndex:](v8, "insertObject:atIndex:", v14, 0);
        }
        else if ( (unsigned __int64)-[NSMutableArray count](v8, "count") <= 0xE )
        {
          -[NSMutableArray addObject:](v8, "addObject:", v14);
        }
      }
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    }
    while ( v11 );
  }
  +[NSKeyedArchiver safe_archiveRootObject:toFile:](
    &OBJC_CLASS___NSKeyedArchiver,
    "safe_archiveRootObject:toFile:",
    v8,
    v7);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v5);
}
