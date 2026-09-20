// -[DLWMuxSocket closeWithError:] @ 0x10004e2a0
void __cdecl -[DLWMuxSocket closeWithError:](DLWMuxSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x23
  void *v9; // x24
  DLWMuxConnection *connection; // x0
  unsigned int flags; // w22
  id WeakRetained; // x21
  DLWMuxSocket *v13; // x0
  DLWMuxSocket *v14; // x22
  NSObject *delegateQueue; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-148h] BYREF
  id v17; // [xsp+28h] [xbp-128h]
  id v18; // [xsp+30h] [xbp-120h]
  id v19; // [xsp+38h] [xbp-118h]
  __int128 v20; // [xsp+40h] [xbp-110h] BYREF
  __int128 v21; // [xsp+50h] [xbp-100h]
  __int128 v22; // [xsp+60h] [xbp-F0h]
  __int128 v23; // [xsp+70h] [xbp-E0h]
  _BYTE v24[128]; // [xsp+88h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  if ( self->connection )
  {
    if ( (self->config & 1) != 0 && -[DLWServer supportsDatagram](self->server, "supportsDatagram") )
    {
      if ( -[NSMutableArray count](self->datagrams, "count") )
      {
        v22 = 0u;
        v23 = 0u;
        v20 = 0u;
        v21 = 0u;
        v5 = objc_retain(self->datagrams);
        v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v5,
               "countByEnumeratingWithState:objects:count:",
               &v20,
               v24,
               16);
        if ( v6 )
        {
          v7 = v6;
          v8 = *(_QWORD *)v21;
          do
          {
            v9 = 0;
            do
            {
              if ( *(_QWORD *)v21 != v8 )
                objc_enumerationMutation(v5);
              self->bytesToAck += (unsigned __int64)objc_msgSend(
                                                      *(id *)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)v9),
                                                      "length");
              v9 = (char *)v9 + 1;
            }
            while ( v7 != v9 );
            v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                   v5,
                   "countByEnumeratingWithState:objects:count:",
                   &v20,
                   v24,
                   16);
          }
          while ( v7 );
        }
        objc_release(v5);
        -[NSMutableArray removeAllObjects](self->datagrams, "removeAllObjects");
      }
    }
    else
    {
      self->bytesToAck += -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
    }
    if ( self->bytesToAck )
    {
      -[DLWMuxConnection didAckWithLength:](self->connection, "didAckWithLength:");
      self->bytesToAck = 0;
    }
    if ( (self->flags & 0x10000) == 0 )
      -[DLWMuxConnection disconnect](self->connection, "disconnect");
    connection = self->connection;
    self->connection = 0;
    objc_release(connection);
  }
  -[DLWMuxSocket endConnectTimeout](self, "endConnectTimeout");
  if ( self->currentRead )
    -[DLWMuxSocket endCurrentRead](self, "endCurrentRead");
  if ( self->currentWrite )
    -[DLWMuxSocket endCurrentWrite](self, "endCurrentWrite");
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[GCDAsyncSocketPreBuffer reset](self->preBuffer, "reset");
  flags = self->flags;
  self->flags = 0;
  if ( (flags & 1) != 0 )
  {
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    if ( (flags & 0x8000) != 0 )
      v13 = 0;
    else
      v13 = self;
    v14 = objc_retain(v13);
    if ( self->delegateQueue
      && (objc_opt_respondsToSelector(WeakRetained, "muxSocketDidDisconnect:withError:") & 1) != 0 )
    {
      delegateQueue = (NSObject *)self->delegateQueue;
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_10004E53C;
      block[3] = &unk_100718890;
      v17 = objc_retain(WeakRetained);
      v18 = objc_retain(v14);
      v19 = objc_retain(v4);
      dispatch_async(delegateQueue, block);
      objc_release(v19);
      objc_release(v18);
      objc_release(v17);
    }
    objc_release(v14);
    objc_release(WeakRetained);
  }
  objc_release(v4);
}
