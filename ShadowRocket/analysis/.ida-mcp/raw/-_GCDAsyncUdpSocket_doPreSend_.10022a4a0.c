// -[GCDAsyncUdpSocket doPreSend] @ 0x10022a4a0
void __cdecl -[GCDAsyncUdpSocket doPreSend](GCDAsyncUdpSocket *self, SEL a2)
{
  unsigned int flags; // w9
  GCDAsyncUdpSendPacket *currentSend; // x8
  const __CFString *v5; // x2
  NSError *v6; // x20
  NSError *resolveError; // x0
  GCDAsyncUdpSendPacket *v8; // x0
  int v9; // w21
  NSData *v10; // x22
  GCDAsyncUdpSendPacket *v11; // x8
  NSData *address; // x23
  NSData *v13; // x22
  NSObject *sendFilterQueue; // x0
  GCDAsyncUdpSendPacket *v15; // x0
  NSObject *v16; // x20
  GCDAsyncUdpSendPacket *v17; // x19
  _QWORD v18[6]; // [xsp+0h] [xbp-C0h] BYREF
  __int64 v19; // [xsp+30h] [xbp-90h] BYREF
  __int64 *v20; // [xsp+38h] [xbp-88h]
  __int64 v21; // [xsp+40h] [xbp-80h]
  char v22; // [xsp+48h] [xbp-78h]
  _QWORD block[5]; // [xsp+50h] [xbp-70h] BYREF
  id v24; // [xsp+78h] [xbp-48h]
  id v25; // [xsp+80h] [xbp-40h] BYREF
  id v26; // [xsp+88h] [xbp-38h] BYREF

  flags = self->flags;
  currentSend = self->currentSend;
  if ( (flags & 8) != 0 )
  {
    if ( !currentSend->resolveInProgress && !currentSend->resolvedAddresses && !currentSend->resolveError )
    {
      objc_storeStrong((id *)&currentSend->address, self->cachedConnectedAddress);
      self->currentSend->addressFamily = self->cachedConnectedFamily;
      goto LABEL_22;
    }
    v5 = CFSTR("Cannot specify destination of packet for connected socket");
    goto LABEL_11;
  }
  if ( !currentSend->resolveInProgress )
  {
    resolveError = currentSend->resolveError;
    if ( resolveError )
    {
      v6 = objc_retain(resolveError);
      goto LABEL_15;
    }
    if ( currentSend->address )
    {
LABEL_22:
      if ( !self->sendFilterBlock || (sendFilterQueue = (NSObject *)self->sendFilterQueue) == 0 )
      {
        -[GCDAsyncUdpSocket doSend](self, "doSend");
        return;
      }
      if ( !self->sendFilterAsync )
      {
        v19 = 0;
        v20 = &v19;
        v21 = 0x2020000000LL;
        v22 = 1;
        v18[0] = _NSConcreteStackBlock;
        v18[1] = 3254779904LL;
        v18[2] = sub_10022A894;
        v18[3] = &unk_100718970;
        v18[4] = self;
        v18[5] = &v19;
        dispatch_sync(sendFilterQueue, v18);
        if ( *((_BYTE *)v20 + 24) == 1 )
        {
          -[GCDAsyncUdpSocket doSend](self, "doSend");
        }
        else
        {
          -[GCDAsyncUdpSocket notifyDidSendDataWithTag:](self, "notifyDidSendDataWithTag:", self->currentSend->tag);
          -[GCDAsyncUdpSocket endCurrentSend](self, "endCurrentSend");
          -[GCDAsyncUdpSocket maybeDequeueSend](self, "maybeDequeueSend");
        }
        _Block_object_dispose(&v19, 8);
        return;
      }
      self->currentSend->filterInProgress = 1;
      v15 = objc_retain(self->currentSend);
      v16 = (NSObject *)self->sendFilterQueue;
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_10022A774;
      block[3] = &unk_1007186A0;
      block[4] = self;
      v24 = v15;
      v17 = objc_retain(v15);
      dispatch_async(v16, block);
      objc_release(v24);
      v8 = v17;
LABEL_16:
      objc_release(v8);
      return;
    }
    if ( currentSend->resolvedAddresses )
    {
      v25 = 0;
      v26 = 0;
      v9 = -[GCDAsyncUdpSocket getAddress:error:fromAddresses:](self, "getAddress:error:fromAddresses:", &v26, &v25);
      v10 = (NSData *)objc_retain(v26);
      v6 = (NSError *)objc_retain(v25);
      v11 = self->currentSend;
      address = v11->address;
      v11->address = v10;
      v13 = objc_retain(v10);
      objc_release(address);
      self->currentSend->addressFamily = v9;
      objc_release(v13);
      if ( v6 )
        goto LABEL_15;
      goto LABEL_22;
    }
    v5 = CFSTR("You must specify destination of packet for a non-connected socket");
LABEL_11:
    v6 = (NSError *)objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket badConfigError:](self, "badConfigError:", v5));
    if ( v6 )
    {
LABEL_15:
      -[GCDAsyncUdpSocket notifyDidNotSendDataWithTag:dueToError:](
        self,
        "notifyDidNotSendDataWithTag:dueToError:",
        self->currentSend->tag,
        v6);
      -[GCDAsyncUdpSocket endCurrentSend](self, "endCurrentSend");
      -[GCDAsyncUdpSocket maybeDequeueSend](self, "maybeDequeueSend");
      v8 = (GCDAsyncUdpSendPacket *)v6;
      goto LABEL_16;
    }
    goto LABEL_22;
  }
  if ( (flags & 0x1000) != 0 )
  {
    -[GCDAsyncUdpSocket suspendSend4Source](self, "suspendSend4Source");
    flags = self->flags;
  }
  if ( (flags & 0x2000) != 0 )
    -[GCDAsyncUdpSocket suspendSend6Source](self, "suspendSend6Source");
}
