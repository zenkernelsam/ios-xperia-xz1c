// -[DLWChainSocket teardown] @ 0x100082448 size=0x208
void __cdecl -[DLWChainSocket teardown](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v3; // x0
  NSMutableDictionary *v4; // x20
  void *v5; // x21
  DLWChainTransport *v6; // x20
  DLWTcpSocket *v7; // x20
  NSMutableDictionary *v8; // x22
  void *v9; // x21
  void *v10; // x0
  void *v11; // x22
  __int64 v12; // x24
  void *v13; // x25
  DLWTcpSocket *v14; // x23
  __int128 v15; // [xsp+0h] [xbp-110h] BYREF
  __int128 v16; // [xsp+10h] [xbp-100h]
  __int128 v17; // [xsp+20h] [xbp-F0h]
  __int128 v18; // [xsp+30h] [xbp-E0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-C8h] BYREF

  if ( !-[DLWChainSocket tearingDown](self, "tearingDown") )
  {
    -[DLWChainSocket setTearingDown:](self, "setTearingDown:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    if ( v3 )
    {
      objc_release(v3);
    }
    else
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
      v5 = -[NSMutableDictionary count](v4, "count");
      objc_release(v4);
      if ( !v5 )
        return;
    }
    -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport teardown](v6, "teardown");
    objc_release(v6);
    -[DLWChainSocket setChainTransport:](self, "setChainTransport:", 0);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v15 = 0u;
    v16 = 0u;
    v17 = 0u;
    v18 = 0u;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets", 0));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](v8, "objectEnumerator"));
    objc_release(v8);
    v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    if ( v10 )
    {
      v11 = v10;
      v12 = *(_QWORD *)v16;
      do
      {
        v13 = 0;
        do
        {
          if ( *(_QWORD *)v16 != v12 )
            objc_enumerationMutation(v9);
          v14 = *(DLWTcpSocket **)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)v13);
          if ( v7 && v7 == v14 )
          {
            objc_release(v7);
            v7 = 0;
          }
          -[DLWTcpSocket invalidateForFinalRelease](v14, "invalidateForFinalRelease");
          v13 = (char *)v13 + 1;
        }
        while ( v11 != v13 );
        v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
      }
      while ( v11 );
    }
    objc_release(v9);
    if ( v7 )
      -[DLWTcpSocket invalidateForFinalRelease](v7, "invalidateForFinalRelease");
    -[DLWChainSocket setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setSockets:](self, "setSockets:", 0);
    objc_release(v7);
  }
}