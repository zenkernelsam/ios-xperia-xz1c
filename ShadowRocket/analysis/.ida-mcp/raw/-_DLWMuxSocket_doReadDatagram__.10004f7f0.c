// -[DLWMuxSocket doReadDatagram:] @ 0x10004f7f0
void __cdecl -[DLWMuxSocket doReadDatagram:](DLWMuxSocket *self, SEL a2, id a3)
{
  id v4; // x0
  __int64 v5; // x1
  void *v6; // x19
  unsigned __int64 bytesToAck; // x2
  NSMutableArray *v8; // x0
  NSMutableArray *datagrams; // x8
  id v10; // x21
  id WeakRetained; // x22
  GCDAsyncReadPacket *v12; // x23
  NSObject *delegateQueue; // x24
  GCDAsyncReadPacket *v14; // x23
  void **v15; // [xsp+0h] [xbp-70h] BYREF
  __int64 v16; // [xsp+8h] [xbp-68h]
  __int64 (__fastcall *v17)(); // [xsp+10h] [xbp-60h]
  void *v18; // [xsp+18h] [xbp-58h]
  id v19; // [xsp+20h] [xbp-50h]
  DLWMuxSocket *v20; // [xsp+28h] [xbp-48h]
  id v21; // [xsp+30h] [xbp-40h]
  id v22; // [xsp+38h] [xbp-38h]

  v4 = objc_retain(a3);
  v6 = v4;
  bytesToAck = self->bytesToAck;
  if ( bytesToAck > 0x10000 || !v4 && bytesToAck )
  {
    -[DLWMuxConnection didAckWithLength:](self->connection, "didAckWithLength:");
    self->bytesToAck = 0;
  }
  if ( !self->datagrams )
  {
    v8 = (NSMutableArray *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v5);
    datagrams = self->datagrams;
    self->datagrams = v8;
    objc_release(datagrams);
  }
  if ( !self->currentRead || (self->flags & 8) != 0 )
  {
    if ( v6 && objc_msgSend(v6, "length") )
      -[NSMutableArray addObject:](self->datagrams, "addObject:", v6);
  }
  else
  {
    if ( v6 && objc_msgSend(v6, "length") )
      -[NSMutableArray addObject:](self->datagrams, "addObject:", v6);
    if ( -[NSMutableArray count](self->datagrams, "count") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->datagrams, "popObject"));
      WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
      if ( self->delegateQueue && (*(_BYTE *)&self->delegateFlags & 2) != 0 )
      {
        v12 = objc_retain(self->currentRead);
        delegateQueue = (NSObject *)self->delegateQueue;
        v15 = _NSConcreteStackBlock;
        v16 = 3254779904LL;
        v17 = sub_10004F9E4;
        v18 = &unk_1007188C0;
        v19 = objc_retain(WeakRetained);
        v20 = self;
        v21 = objc_retain(v10);
        v22 = v12;
        v14 = objc_retain(v12);
        dispatch_async(delegateQueue, &v15);
        objc_release(v22);
        objc_release(v21);
        objc_release(v19);
        objc_release(v14);
      }
      self->bytesToAck += (unsigned __int64)objc_msgSend(v10, "length", v15, v16, v17, v18);
      -[DLWMuxSocket endCurrentRead](self, "endCurrentRead");
      objc_release(WeakRetained);
      objc_release(v10);
    }
    if ( -[NSMutableArray count](self->datagrams, "count") )
    {
      -[DLWMuxSocket maybeDequeueRead](self, "maybeDequeueRead");
    }
    else if ( (self->flags & 0x4000) != 0 )
    {
      -[DLWMuxSocket doReadEOF](self, "doReadEOF");
    }
  }
  objc_release(v6);
}
