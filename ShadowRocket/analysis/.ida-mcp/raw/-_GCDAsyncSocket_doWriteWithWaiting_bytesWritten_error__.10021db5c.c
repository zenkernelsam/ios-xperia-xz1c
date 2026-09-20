// -[GCDAsyncSocket doWriteWithWaiting:bytesWritten:error:] @ 0x10021db5c
void __cdecl -[GCDAsyncSocket doWriteWithWaiting:bytesWritten:error:](
        GCDAsyncSocket *self,
        SEL a2,
        bool a3,
        unsigned __int64 a4,
        id a5)
{
  _BOOL4 v6; // w22
  id v8; // x19
  GCDAsyncWritePacket *currentWrite; // x9
  GCDAsyncWritePacket *v10; // x9
  NSData *buffer; // x0
  void *bytesDone; // x23
  GCDSSLFragment *v13; // x0
  unsigned int v14; // w8
  GCDSSLFragment *v15; // x0
  GCDSSLFragment *fragment; // x0
  id WeakRetained; // x0
  void *v18; // x22
  NSObject *delegateQueue; // x23
  signed __int64 tag; // x24
  NSObject *socketQueue; // x0
  _QWORD block[4]; // [xsp+8h] [xbp-98h] BYREF
  id v23; // [xsp+28h] [xbp-78h]
  GCDAsyncSocket *v24; // [xsp+30h] [xbp-70h]
  unsigned __int64 v25; // [xsp+38h] [xbp-68h]
  signed __int64 v26; // [xsp+40h] [xbp-60h]
  _QWORD v27[5]; // [xsp+48h] [xbp-58h] BYREF

  v6 = a3;
  v8 = objc_retain(a5);
  if ( v6 )
  {
    self->flags &= ~0x80u;
    -[GCDAsyncSocket resumeWriteSource](self, "resumeWriteSource");
  }
  currentWrite = self->currentWrite;
  if ( currentWrite )
  {
    if ( !a4 )
      goto LABEL_12;
    currentWrite->bytesDone += a4;
    v10 = self->currentWrite;
    buffer = v10->buffer;
    if ( buffer )
    {
      bytesDone = (void *)v10->bytesDone;
      if ( bytesDone == (void *)-[NSData length](buffer, "length") )
        goto LABEL_7;
LABEL_12:
      if ( !v8 && !v6 )
      {
        self->flags &= ~0x80u;
        fragment = self->fragment;
        if ( !fragment )
        {
          -[GCDAsyncSocket resumeWriteSource](self, "resumeWriteSource");
          if ( !a4 )
            goto LABEL_21;
          goto LABEL_17;
        }
        -[GCDSSLFragment setState:](fragment, "setState:", 1);
      }
      if ( !a4 )
        goto LABEL_21;
LABEL_17:
      WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
      v18 = WeakRetained;
      delegateQueue = (NSObject *)self->delegateQueue;
      if ( delegateQueue && (*(_WORD *)&self->delegateFlags & 0x100) != 0 )
      {
        tag = self->currentWrite->tag;
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_10021DDB4;
        block[3] = &unk_100718B80;
        v23 = objc_retain(WeakRetained);
        v24 = self;
        v25 = a4;
        v26 = tag;
        dispatch_async(delegateQueue, block);
        objc_release(v23);
      }
      objc_release(v18);
LABEL_21:
      if ( !v8 )
        goto LABEL_23;
LABEL_22:
      -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v8);
      goto LABEL_23;
    }
    if ( v10->bytesLength != v10->bytesDone )
      goto LABEL_12;
  }
LABEL_7:
  -[GCDAsyncSocket completeCurrentWrite](self, "completeCurrentWrite");
  if ( v8 )
    goto LABEL_22;
  v13 = self->fragment;
  if ( !v13 )
    goto LABEL_28;
  v14 = -[GCDSSLFragment isCompleted](v13, "isCompleted");
  v15 = self->fragment;
  if ( v14 )
  {
    self->fragment = 0;
    objc_release(v15);
  }
  else
  {
    -[GCDSSLFragment setState:](v15, "setState:", 2);
  }
  if ( !self->fragment )
  {
LABEL_28:
    socketQueue = (NSObject *)self->socketQueue;
    v27[0] = _NSConcreteStackBlock;
    v27[1] = 3254779904LL;
    v27[2] = sub_10021DD84;
    v27[3] = &unk_100718448;
    v27[4] = self;
    dispatch_async(socketQueue, v27);
  }
LABEL_23:
  objc_release(v8);
}
