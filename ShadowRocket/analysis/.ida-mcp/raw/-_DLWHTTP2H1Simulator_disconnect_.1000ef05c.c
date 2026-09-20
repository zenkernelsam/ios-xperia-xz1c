// -[DLWHTTP2H1Simulator disconnect] @ 0x1000ef05c
void __cdecl -[DLWHTTP2H1Simulator disconnect](DLWHTTP2H1Simulator *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x20
  NSMutableDictionary *v5; // x21
  NSMutableSet *v6; // x21
  void *v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x24
  void *i; // x25
  void *v12; // x23
  NSMutableArray *v13; // x21
  void *v14; // x0
  void *v15; // x22
  __int64 v16; // x24
  void *j; // x25
  void *v18; // x23
  NSMutableArray *v19; // x21
  __int128 v20; // [xsp+0h] [xbp-1D0h] BYREF
  __int128 v21; // [xsp+10h] [xbp-1C0h]
  __int128 v22; // [xsp+20h] [xbp-1B0h]
  __int128 v23; // [xsp+30h] [xbp-1A0h]
  __int128 v24; // [xsp+40h] [xbp-190h] BYREF
  __int128 v25; // [xsp+50h] [xbp-180h]
  __int128 v26; // [xsp+60h] [xbp-170h]
  __int128 v27; // [xsp+70h] [xbp-160h]
  _BYTE v28[128]; // [xsp+88h] [xbp-148h] BYREF
  _BYTE v29[128]; // [xsp+108h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  v4 = -[NSMutableDictionary copy](v3, "copy");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator pendingRequests](self, "pendingRequests"));
  -[NSMutableSet removeAllObjects](v6, "removeAllObjects");
  objc_release(v6);
  v26 = 0u;
  v27 = 0u;
  v24 = 0u;
  v25 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "allValues"));
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v24, v29, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v25;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v25 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(void **)(*((_QWORD *)&v24 + 1) + 8LL * (_QWORD)i);
        objc_msgSend(v12, "setDelegate:", 0);
        objc_msgSend(v12, "close");
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v24, v29, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  v22 = 0u;
  v23 = 0u;
  v20 = 0u;
  v21 = 0u;
  v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections", 0));
  v14 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
          v13,
          "countByEnumeratingWithState:objects:count:",
          &v20,
          v28,
          16);
  if ( v14 )
  {
    v15 = v14;
    v16 = *(_QWORD *)v21;
    do
    {
      for ( j = 0; j != v15; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v21 != v16 )
          objc_enumerationMutation(v13);
        v18 = *(void **)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)j);
        objc_msgSend(v18, "setDelegate:", 0);
        objc_msgSend(v18, "close");
      }
      v15 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
              v13,
              "countByEnumeratingWithState:objects:count:",
              &v20,
              v28,
              16);
    }
    while ( v15 );
  }
  objc_release(v13);
  v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections"));
  -[NSMutableArray removeAllObjects](v19, "removeAllObjects");
  objc_release(v19);
  -[DLWHTTP2H1Simulator setState:](self, "setState:", 0);
  objc_release(v4);
}
