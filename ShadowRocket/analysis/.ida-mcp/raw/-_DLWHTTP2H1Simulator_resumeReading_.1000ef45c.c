// -[DLWHTTP2H1Simulator resumeReading] @ 0x1000ef45c
void __cdecl -[DLWHTTP2H1Simulator resumeReading](DLWHTTP2H1Simulator *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x20
  void *v5; // x0
  void *v6; // x21
  __int64 v7; // x22
  void *v8; // x23
  NSMutableArray *v9; // x19
  void *v10; // x0
  void *v11; // x20
  __int64 v12; // x21
  void *v13; // x22
  __int128 v14; // [xsp+0h] [xbp-1C0h] BYREF
  __int128 v15; // [xsp+10h] [xbp-1B0h]
  __int128 v16; // [xsp+20h] [xbp-1A0h]
  __int128 v17; // [xsp+30h] [xbp-190h]
  __int128 v18; // [xsp+40h] [xbp-180h] BYREF
  __int128 v19; // [xsp+50h] [xbp-170h]
  __int128 v20; // [xsp+60h] [xbp-160h]
  __int128 v21; // [xsp+70h] [xbp-150h]
  _BYTE v22[128]; // [xsp+88h] [xbp-138h] BYREF
  _BYTE v23[128]; // [xsp+108h] [xbp-B8h] BYREF

  if ( -[DLWHTTP2H1Simulator readSuspended](self, "readSuspended") )
  {
    -[DLWHTTP2H1Simulator setReadSuspended:](self, "setReadSuspended:", 0);
    v20 = 0u;
    v21 = 0u;
    v18 = 0u;
    v19 = 0u;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v3, "allValues"));
    objc_release(v3);
    v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v18, v23, 16);
    if ( v5 )
    {
      v6 = v5;
      v7 = *(_QWORD *)v19;
      do
      {
        v8 = 0;
        do
        {
          if ( *(_QWORD *)v19 != v7 )
            objc_enumerationMutation(v4);
          objc_msgSend(*(id *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v8), "resumeReading");
          v8 = (char *)v8 + 1;
        }
        while ( v6 != v8 );
        v6 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v18, v23, 16);
      }
      while ( v6 );
    }
    objc_release(v4);
    v16 = 0u;
    v17 = 0u;
    v14 = 0u;
    v15 = 0u;
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections", 0));
    v10 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
            v9,
            "countByEnumeratingWithState:objects:count:",
            &v14,
            v22,
            16);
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
          objc_msgSend(*(id *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v13), "resumeReading");
          v13 = (char *)v13 + 1;
        }
        while ( v11 != v13 );
        v11 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                v9,
                "countByEnumeratingWithState:objects:count:",
                &v14,
                v22,
                16);
      }
      while ( v11 );
    }
    objc_release(v9);
  }
}
