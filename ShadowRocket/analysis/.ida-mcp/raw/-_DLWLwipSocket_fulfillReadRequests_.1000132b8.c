// -[DLWLwipSocket fulfillReadRequests] @ 0x1000132b8
void __cdecl -[DLWLwipSocket fulfillReadRequests](DLWLwipSocket *self, SEL a2)
{
  char v3; // w23
  id v4; // x20
  unsigned __int64 incomingBytesAvailable; // x22
  unsigned int v6; // w23
  char *v7; // x0
  char *v8; // x8
  char *v9; // x24
  NSMutableData *v10; // x22
  void *v11; // x23
  NSUInteger v12; // x0
  char *v13; // x25
  void *v14; // x26
  unsigned int v15; // w0
  char *v16; // x2
  id WeakRetained; // x0
  void *v18; // x23
  void *v19; // x24
  NSObject *delegateQueue; // x25
  _QWORD v21[4]; // [xsp+0h] [xbp-A0h] BYREF
  id v22; // [xsp+20h] [xbp-80h]
  DLWLwipSocket *v23; // [xsp+28h] [xbp-78h]
  id v24; // [xsp+30h] [xbp-70h]
  void *v25; // [xsp+38h] [xbp-68h]

  if ( (self->flags & 0x100) != 0 && self->opensslContext )
    -[DLWLwipSocket fillTLSPlainBuffer](self, "fillTLSPlainBuffer");
  v3 = 0;
  if ( -[NSMutableArray count](self->readQueue, "count") )
  {
    while ( 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](self->readQueue, "firstObject"));
      if ( (unsigned int)objc_msgSend(v4, "requiresTLS") )
      {
        if ( (self->flags & 0x100) == 0 )
          break;
      }
      if ( (unsigned int)objc_msgSend(v4, "requiresTLS") )
      {
        incomingBytesAvailable = -[NSMutableData length](self->tlsPlainBuffer, "length");
        if ( !incomingBytesAvailable )
          goto LABEL_35;
      }
      else
      {
        incomingBytesAvailable = self->incomingBytesAvailable;
        if ( !incomingBytesAvailable )
        {
LABEL_35:
          objc_release(v4);
          goto LABEL_36;
        }
      }
      if ( (unsigned int)objc_msgSend(v4, "exactLength")
        && incomingBytesAvailable < (unsigned __int64)objc_msgSend(v4, "length") )
      {
        goto LABEL_44;
      }
      v6 = (unsigned int)objc_msgSend(v4, "exactLength");
      v7 = (char *)objc_msgSend(v4, "length");
      if ( incomingBytesAvailable >= (unsigned __int64)v7 )
        v8 = v7;
      else
        v8 = (char *)incomingBytesAvailable;
      if ( v6 )
        v9 = v7;
      else
        v9 = v8;
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "buffer"));
      v11 = -[NSMutableData length](v10, "length");
      if ( v10 )
      {
        if ( objc_msgSend(v4, "bufferOffset") )
        {
          -[NSMutableData setLength:](v10, "setLength:", objc_msgSend(v4, "bufferOffset"));
          v12 = (NSUInteger)objc_msgSend(v4, "bufferOffset");
        }
        else
        {
          v12 = -[NSMutableData length](v10, "length");
        }
        v13 = (char *)v12;
        -[NSMutableData setLength:](v10, "setLength:", &v9[v12]);
      }
      else
      {
        v10 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v9));
        v13 = 0;
      }
      v14 = -[NSMutableData mutableBytes](objc_retainAutorelease(v10), "mutableBytes");
      v15 = (unsigned int)objc_msgSend(v4, "requiresTLS");
      v16 = &v13[(_QWORD)v14];
      if ( v15 )
      {
        if ( !-[DLWLwipSocket consumeApplicationBytesIntoBuffer:length:](
                self,
                "consumeApplicationBytesIntoBuffer:length:",
                v16,
                v9) )
          goto LABEL_42;
      }
      else if ( !-[DLWLwipSocket consumeIncomingBytesIntoBuffer:length:](
                   self,
                   "consumeIncomingBytesIntoBuffer:length:",
                   v16,
                   v9) )
      {
LABEL_42:
        -[NSMutableData setLength:](v10, "setLength:", v11);
        objc_release(v10);
        goto LABEL_44;
      }
      -[NSMutableArray removeObjectAtIndex:](self->readQueue, "removeObjectAtIndex:", 0);
      -[DLWLwipSocket restartReadTimeout](self, "restartReadTimeout");
      WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
      v18 = WeakRetained;
      if ( self->delegateQueue
        && WeakRetained
        && (objc_opt_respondsToSelector(WeakRetained, "lwipSocket:didReadData:withTag:") & 1) != 0 )
      {
        v19 = objc_msgSend(v4, "tag");
        delegateQueue = (NSObject *)self->delegateQueue;
        v21[0] = _NSConcreteStackBlock;
        v21[1] = 3254779904LL;
        v21[2] = sub_100013604;
        v21[3] = &unk_1007188F0;
        v22 = objc_retain(v18);
        v23 = self;
        v24 = objc_retain(v10);
        v25 = v19;
        dispatch_async(delegateQueue, v21);
        objc_release(v24);
        objc_release(v22);
      }
      objc_release(v18);
      objc_release(v10);
      objc_release(v4);
      v3 = 1;
      if ( !-[NSMutableArray count](self->readQueue, "count") )
        goto LABEL_36;
    }
    -[DLWLwipSocket maybeStartTLS](self, "maybeStartTLS");
    goto LABEL_44;
  }
LABEL_36:
  -[DLWLwipSocket maybeStartTLS](self, "maybeStartTLS");
  -[DLWLwipSocket flushDelayedTcpRecvedIfNeeded](self, "flushDelayedTcpRecvedIfNeeded");
  if ( (self->flags & 0x10) != 0
    && !self->incomingBytesAvailable
    && !-[NSMutableData length](self->tlsPlainBuffer, "length")
    && ((v3 & 1) != 0 || -[NSMutableArray count](self->readQueue, "count")) )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           -[DLWLwipSocket errorWithCode:message:](
             self,
             "errorWithCode:message:",
             7,
             CFSTR("socket closed by remote peer")));
    -[DLWLwipSocket closeWithError:abort:](self, "closeWithError:abort:", v4, 0);
LABEL_44:
    objc_release(v4);
  }
}
