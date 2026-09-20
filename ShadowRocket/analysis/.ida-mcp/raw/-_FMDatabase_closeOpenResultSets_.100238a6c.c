// -[FMDatabase closeOpenResultSets] @ 0x100238a6c
void __cdecl -[FMDatabase closeOpenResultSets](FMDatabase *self, SEL a2)
{
  void *v3; // x0
  id v4; // x20
  void *v5; // x0
  void *v6; // x21
  __int64 v7; // x24
  void *i; // x25
  void *v9; // x22
  void *v10; // x23
  __int128 v11; // [xsp+0h] [xbp-110h] BYREF
  __int128 v12; // [xsp+10h] [xbp-100h]
  __int128 v13; // [xsp+20h] [xbp-F0h]
  __int128 v14; // [xsp+30h] [xbp-E0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = -[NSMutableSet copy](self->_openResultSets, "copy");
  v11 = 0u;
  v12 = 0u;
  v13 = 0u;
  v14 = 0u;
  v4 = objc_retain(v3);
  v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v12;
    do
    {
      for ( i = 0; i != v6; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v12 != v7 )
          objc_enumerationMutation(v4);
        v9 = *(void **)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)i);
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "pointerValue", (_QWORD)v11));
        objc_msgSend(v10, "setParentDB:", 0);
        objc_msgSend(v10, "close");
        -[NSMutableSet removeObject:](self->_openResultSets, "removeObject:", v9);
        objc_release(v10);
      }
      v6 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
    }
    while ( v6 );
  }
  objc_release(v4);
  objc_release(v4);
}
