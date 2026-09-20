// -[DLWXHTTPSession cleanup] @ 0x10005bffc size=0x248
void __cdecl -[DLWXHTTPSession cleanup](DLWXHTTPSession *self, SEL a2)
{
  DLWXHTTPConfig *v3; // x20
  unsigned int v4; // w21
  GCDLinkedMap *v5; // x21
  id v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x22
  void *j; // x23
  GCDLinkedMap *v11; // x20
  NSMutableDictionary *v12; // x21
  void *v13; // x0
  void *v14; // x21
  __int64 v15; // x22
  void *i; // x23
  NSMutableDictionary *v17; // x20
  NSMutableIndexSet *v18; // x19
  __int128 v19; // [xsp+0h] [xbp-1C0h] BYREF
  __int128 v20; // [xsp+10h] [xbp-1B0h]
  __int128 v21; // [xsp+20h] [xbp-1A0h]
  __int128 v22; // [xsp+30h] [xbp-190h]
  __int128 v23; // [xsp+40h] [xbp-180h] BYREF
  __int128 v24; // [xsp+50h] [xbp-170h]
  __int128 v25; // [xsp+60h] [xbp-160h]
  __int128 v26; // [xsp+70h] [xbp-150h]
  _BYTE v27[128]; // [xsp+88h] [xbp-138h] BYREF
  _BYTE v28[128]; // [xsp+108h] [xbp-B8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
  v4 = -[DLWXHTTPConfig httpVersion](v3, "httpVersion");
  objc_release(v3);
  if ( v4 < 2 )
  {
    v21 = 0u;
    v22 = 0u;
    *((_QWORD *)&v19 + 1) = 0;
    v20 = 0u;
    v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession map](self, "map", 0));
    v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](v12, "objectEnumerator"));
    objc_release(v12);
    v13 = -[GCDLinkedMap countByEnumeratingWithState:objects:count:](
            v11,
            "countByEnumeratingWithState:objects:count:",
            &v19,
            v27,
            16);
    if ( v13 )
    {
      v14 = v13;
      v15 = *(_QWORD *)v20;
      do
      {
        for ( i = 0; i != v14; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v20 != v15 )
            objc_enumerationMutation(v11);
          objc_msgSend(*(id *)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i), "cleanup");
        }
        v14 = -[GCDLinkedMap countByEnumeratingWithState:objects:count:](
                v11,
                "countByEnumeratingWithState:objects:count:",
                &v19,
                v27,
                16);
      }
      while ( v14 );
    }
  }
  else
  {
    v25 = 0u;
    v26 = 0u;
    v23 = 0u;
    v24 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession lmap](self, "lmap"));
    v6 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectEnumerator](v5, "objectEnumerator"));
    objc_release(v5);
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v23, v28, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v24;
      do
      {
        for ( j = 0; j != v8; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v24 != v9 )
            objc_enumerationMutation(v6);
          objc_msgSend(*(id *)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)j), "cleanup");
        }
        v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v23, v28, 16);
      }
      while ( v8 );
    }
    objc_release(v6);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession lmap](self, "lmap"));
    -[GCDLinkedMap removeAllObjects](v11, "removeAllObjects");
  }
  objc_release(v11);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession map](self, "map"));
  -[NSMutableDictionary removeAllObjects](v17, "removeAllObjects");
  objc_release(v17);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadStreamIds](self, "downloadStreamIds"));
  -[NSMutableIndexSet removeAllIndexes](v18, "removeAllIndexes");
  objc_release(v18);
}