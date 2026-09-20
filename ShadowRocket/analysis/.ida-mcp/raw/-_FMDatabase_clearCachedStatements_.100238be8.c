// -[FMDatabase clearCachedStatements] @ 0x100238be8
void __cdecl -[FMDatabase clearCachedStatements](FMDatabase *self, SEL a2)
{
  void *v3; // x20
  void *v4; // x0
  void *v5; // x21
  __int64 v6; // x24
  void *v7; // x25
  void *v8; // x0
  void *v9; // x22
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x26
  void *v13; // x27
  __int128 v14; // [xsp+0h] [xbp-1E0h] BYREF
  __int128 v15; // [xsp+10h] [xbp-1D0h]
  __int128 v16; // [xsp+20h] [xbp-1C0h]
  __int128 v17; // [xsp+30h] [xbp-1B0h]
  __int128 v18; // [xsp+40h] [xbp-1A0h] BYREF
  __int128 v19; // [xsp+50h] [xbp-190h]
  __int128 v20; // [xsp+60h] [xbp-180h]
  __int128 v21; // [xsp+70h] [xbp-170h]
  _BYTE v22[128]; // [xsp+88h] [xbp-158h] BYREF
  _BYTE v23[128]; // [xsp+108h] [xbp-D8h] BYREF

  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](self->_cachedStatements, "objectEnumerator"));
  v4 = objc_msgSend(v3, "countByEnumeratingWithState:objects:count:", &v18, v23, 16);
  if ( v4 )
  {
    v5 = v4;
    v6 = *(_QWORD *)v19;
    do
    {
      v7 = 0;
      do
      {
        if ( *(_QWORD *)v19 != v6 )
          objc_enumerationMutation(v3);
        v8 = *(void **)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v7);
        v14 = 0u;
        v15 = 0u;
        v16 = 0u;
        v17 = 0u;
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "allObjects", 0));
        v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v14, v22, 16);
        if ( v10 )
        {
          v11 = v10;
          v12 = *(_QWORD *)v15;
          do
          {
            v13 = 0;
            do
            {
              if ( *(_QWORD *)v15 != v12 )
                objc_enumerationMutation(v9);
              objc_msgSend(*(id *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v13), "close");
              v13 = (char *)v13 + 1;
            }
            while ( v11 != v13 );
            v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v14, v22, 16);
          }
          while ( v11 );
        }
        objc_release(v9);
        v7 = (char *)v7 + 1;
      }
      while ( v7 != v5 );
      v5 = objc_msgSend(v3, "countByEnumeratingWithState:objects:count:", &v18, v23, 16);
    }
    while ( v5 );
  }
  objc_release(v3);
  -[NSMutableDictionary removeAllObjects](self->_cachedStatements, "removeAllObjects");
}
