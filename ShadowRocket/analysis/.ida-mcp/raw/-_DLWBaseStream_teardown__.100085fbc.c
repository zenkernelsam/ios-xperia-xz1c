// -[DLWBaseStream teardown:] @ 0x100085fbc
void __cdecl -[DLWBaseStream teardown:](DLWBaseStream *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  DLWBackend *v5; // x20
  DLWBackend *v6; // x20
  DLWChainSocket *v7; // x20
  DLWChainSocket *v8; // x20
  DLWBackend *v9; // x20
  DLWBackend *v10; // x20
  DLWChainSocket *v11; // x20
  DLWChainSocket *v12; // x20
  DLWChainSocket *v13; // x20
  DLWBackend *v14; // x0
  DLWBackend *v15; // x21
  DLWBackend *v16; // x22
  unsigned int v17; // w23
  DLWBackend *v18; // x21
  DLWBackend *v19; // x20

  v3 = a3;
  if ( (-[DLWBaseStream flags](self, "flags") & 0x100) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      -[DLWBackend setDelegate:](v10, "setDelegate:", 0);
      objc_release(v10);
      -[DLWBaseStream setBackend:](self, "setBackend:", 0);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    objc_release(v11);
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWChainSocket teardown](v12, "teardown");
      objc_release(v12);
      -[DLWBaseStream setRemote:](self, "setRemote:", 0);
    }
  }
  else if ( v3 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    objc_release(v5);
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      -[DLWBaseStream setBackend:](self, "setBackend:", 0);
      -[DLWBaseStream releaseBackendAfterCurrentQueueTurn:](self, "releaseBackendAfterCurrentQueueTurn:", v6);
      objc_release(v6);
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWBaseStream setRemote:](self, "setRemote:", 0);
LABEL_15:
      -[DLWBaseStream teardownRemoteAfterCurrentQueueTurn:](self, "teardownRemoteAfterCurrentQueueTurn:", v8);
LABEL_16:
      objc_release(v8);
    }
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    objc_release(v13);
    if ( v13 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWBaseStream setRemote:](self, "setRemote:", 0);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      if ( v14 )
      {
        v15 = v14;
        v16 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
        v17 = -[DLWBackend shouldCloseGracefully](v16, "shouldCloseGracefully");
        objc_release(v16);
        objc_release(v15);
        if ( v17 )
        {
          v18 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
          -[DLWBaseStream setBackend:](self, "setBackend:", 0);
          -[DLWBaseStream releaseBackendAfterCurrentQueueTurn:](self, "releaseBackendAfterCurrentQueueTurn:", v18);
          objc_release(v18);
        }
      }
      goto LABEL_15;
    }
    v19 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    objc_release(v19);
    if ( v19 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      -[DLWBaseStream setBackend:](self, "setBackend:", 0);
      -[DLWBaseStream releaseBackendAfterCurrentQueueTurn:](self, "releaseBackendAfterCurrentQueueTurn:", v8);
      goto LABEL_16;
    }
  }
}
