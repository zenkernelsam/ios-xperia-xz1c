// -[GCDAsyncSocket didConnect:] @ 0x1002157c8
void __cdecl -[GCDAsyncSocket didConnect:](GCDAsyncSocket *self, SEL a2, int a3)
{
  void *v3; // x29
  void *v4; // x30
  NSString *v6; // x19
  unsigned __int16 v7; // w23
  NSURL *v8; // x21
  id WeakRetained; // x22
  OS_dispatch_queue *delegateQueue; // x8
  NSObject *v11; // x23
  id *v12; // x0
  NSObject *v13; // x24
  __int64 socket4FD; // x23
  id v15; // x23
  _QWORD block[4]; // [xsp+10h] [xbp-D0h] BYREF
  id v17; // [xsp+30h] [xbp-B0h]
  id v18; // [xsp+38h] [xbp-A8h]
  id v19; // [xsp+40h] [xbp-A0h] BYREF
  _QWORD v20[4]; // [xsp+48h] [xbp-98h] BYREF
  id v21; // [xsp+68h] [xbp-78h]
  id v22; // [xsp+70h] [xbp-70h]
  id v23; // [xsp+78h] [xbp-68h] BYREF
  unsigned __int16 v24; // [xsp+80h] [xbp-60h]
  id v25[11]; // [xsp+88h] [xbp-58h] BYREF

  if ( self->stateIndex != a3 )
    return;
  v25[9] = v3;
  v25[10] = v4;
  self->flags |= 2u;
  -[GCDAsyncSocket endConnectTimeout](self, "endConnectTimeout");
  v6 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectedHost](self, "connectedHost"));
  v7 = -[GCDAsyncSocket connectedPort](self, "connectedPort");
  v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectedUrl](self, "connectedUrl"));
  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  delegateQueue = self->delegateQueue;
  if ( delegateQueue && v6 && (*(_WORD *)&self->delegateFlags & 4) != 0 )
  {
    objc_initWeak(v25, self);
    v13 = (NSObject *)self->delegateQueue;
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_100215A40;
    v20[3] = &unk_100718F50;
    objc_copyWeak(&v23, v25);
    v21 = objc_retain(WeakRetained);
    v22 = objc_retain(v6);
    v24 = v7;
    dispatch_async(v13, v20);
    objc_release(v22);
    objc_release(v21);
    v12 = &v23;
  }
  else
  {
    if ( !delegateQueue || !v8 || (*(_WORD *)&self->delegateFlags & 8) == 0 )
      goto LABEL_11;
    objc_initWeak(v25, self);
    v11 = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100215B00;
    block[3] = &unk_100718FB0;
    objc_copyWeak(&v19, v25);
    v17 = objc_retain(WeakRetained);
    v18 = objc_retain(v8);
    dispatch_async(v11, block);
    objc_release(v18);
    objc_release(v17);
    v12 = &v19;
  }
  objc_destroyWeak(v12);
  objc_destroyWeak(v25);
LABEL_11:
  socket4FD = (unsigned int)self->socket4FD;
  if ( (_DWORD)socket4FD == -1 )
  {
    socket4FD = (unsigned int)self->socket6FD;
    if ( (_DWORD)socket4FD == -1 )
      socket4FD = (unsigned int)self->socketUN;
  }
  if ( fcntl(socket4FD, 4, 4) == -1 )
  {
    v15 = objc_retainAutoreleasedReturnValue(
            -[GCDAsyncSocket otherError:](
              self,
              "otherError:",
              CFSTR("Error enabling non-blocking IO on socket (fcntl)")));
    -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v15);
    objc_release(v15);
  }
  else
  {
    -[GCDAsyncSocket setupReadAndWriteSourcesForNewlyConnectedSocket:](
      self,
      "setupReadAndWriteSourcesForNewlyConnectedSocket:",
      socket4FD);
    -[GCDAsyncSocket maybeDequeueRead](self, "maybeDequeueRead");
    -[GCDAsyncSocket maybeDequeueWrite](self, "maybeDequeueWrite");
  }
  objc_release(WeakRetained);
  objc_release(v8);
  objc_release(v6);
}
