// -[GCDAsyncUdpSocket doReceive] @ 0x10022b35c
void __cdecl -[GCDAsyncUdpSocket doReceive](GCDAsyncUdpSocket *self, SEL a2)
{
  unsigned int flags; // w8
  size_t max4ReceiveSize; // x21
  void *v5; // x20
  ssize_t v6; // x0
  ssize_t v7; // x23
  unsigned __int64 socket4FDBytesAvailable; // x8
  bool v9; // cf
  unsigned __int64 v10; // x8
  NSData *v11; // x20
  NSData *v12; // x21
  size_t max6ReceiveSize; // x21
  void *v14; // x20
  ssize_t v15; // x0
  unsigned __int64 socket6FDBytesAvailable; // x8
  unsigned __int64 v17; // x8
  NSData *v18; // x22
  NSData *v19; // x0
  NSData *v20; // x23
  NSData *v21; // x0
  unsigned __int8 v22; // w24
  NSData *v23; // x23
  id v24; // x23
  NSData *v25; // x0
  NSObject *receiveFilterQueue; // x24
  id *v27; // x26
  id *v28; // x28
  int v29; // w24
  int v30; // w25
  unsigned int v31; // w8
  NSData *v32; // x25
  NSData *v33; // x26
  void **v34; // [xsp+0h] [xbp-140h] BYREF
  __int64 v35; // [xsp+8h] [xbp-138h]
  __int64 (__fastcall *v36)(); // [xsp+10h] [xbp-130h]
  void *v37; // [xsp+18h] [xbp-128h]
  GCDAsyncUdpSocket *v38; // [xsp+20h] [xbp-120h]
  NSData *v39; // [xsp+28h] [xbp-118h] BYREF
  _QWORD v40[3]; // [xsp+30h] [xbp-110h] BYREF
  _QWORD block[5]; // [xsp+48h] [xbp-F8h] BYREF
  NSData *v42; // [xsp+70h] [xbp-D0h] BYREF
  _QWORD v43[3]; // [xsp+78h] [xbp-C8h] BYREF
  socklen_t v44[2]; // [xsp+90h] [xbp-B0h] BYREF
  socklen_t *v45; // [xsp+98h] [xbp-A8h]
  __int64 v46; // [xsp+A0h] [xbp-A0h]
  char v47; // [xsp+A8h] [xbp-98h]
  sockaddr v48; // [xsp+B0h] [xbp-90h] BYREF
  __int64 v49; // [xsp+C0h] [xbp-80h]
  __int64 (__fastcall *v50)(); // [xsp+C8h] [xbp-78h]
  __int64 (__fastcall *v51)(); // [xsp+D0h] [xbp-70h]
  id v52; // [xsp+D8h] [xbp-68h]

  flags = self->flags;
  if ( (flags & 0x30) == 0 || (flags & 0x10) != 0 && self->pendingFilterOperations )
  {
    if ( self->socket4FDBytesAvailable )
      -[GCDAsyncUdpSocket suspendReceive4Source](self, "suspendReceive4Source");
    if ( self->socket6FDBytesAvailable )
      -[GCDAsyncUdpSocket suspendReceive6Source](self, "suspendReceive6Source");
    return;
  }
  if ( self->socket4FDBytesAvailable )
  {
    if ( (flags & 8) == 0 )
    {
      if ( self->socket6FDBytesAvailable )
      {
        self->flags = flags ^ 0x10000;
        if ( (flags & 0x10000) == 0 )
        {
LABEL_22:
          v44[0] = 28;
          max6ReceiveSize = self->max6ReceiveSize;
          v14 = malloc(max6ReceiveSize);
          v15 = recvfrom(self->socket6FD, v14, max6ReceiveSize, 0, &v48, v44);
          v7 = v15;
          if ( v15 < 1 )
          {
            self->socket6FDBytesAvailable = 0;
            free(v14);
            v18 = 0;
            v11 = 0;
          }
          else
          {
            socket6FDBytesAvailable = self->socket6FDBytesAvailable;
            v9 = socket6FDBytesAvailable >= v15;
            v17 = socket6FDBytesAvailable - v15;
            if ( !v9 )
              v17 = 0;
            self->socket6FDBytesAvailable = v17;
            if ( v15 != max6ReceiveSize )
              v14 = realloc(v14, v15);
            self->countOfBytesReceived += v7;
            v11 = objc_retainAutoreleasedReturnValue(
                    +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                      &OBJC_CLASS___NSData,
                      "dataWithBytesNoCopy:length:freeWhenDone:",
                      v14,
                      v7,
                      1));
            v18 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v48, v44[0]));
          }
          v12 = 0;
          if ( !v7 )
            goto LABEL_41;
          goto LABEL_33;
        }
      }
LABEL_16:
      v44[0] = 16;
      max4ReceiveSize = self->max4ReceiveSize;
      v5 = malloc(max4ReceiveSize);
      v6 = recvfrom(self->socket4FD, v5, max4ReceiveSize, 0, &v48, v44);
      v7 = v6;
      if ( v6 < 1 )
      {
        self->socket4FDBytesAvailable = 0;
        free(v5);
        v12 = 0;
        v11 = 0;
      }
      else
      {
        socket4FDBytesAvailable = self->socket4FDBytesAvailable;
        v9 = socket4FDBytesAvailable >= v6;
        v10 = socket4FDBytesAvailable - v6;
        if ( !v9 )
          v10 = 0;
        self->socket4FDBytesAvailable = v10;
        if ( v6 != max4ReceiveSize )
          v5 = realloc(v5, v6);
        self->countOfBytesReceived += v7;
        v11 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytesNoCopy:length:freeWhenDone:",
                  v5,
                  v7,
                  1));
        v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v48, v44[0]));
      }
      v18 = 0;
      if ( !v7 )
        goto LABEL_41;
LABEL_33:
      if ( (v7 & 0x8000000000000000LL) == 0 )
      {
        if ( (self->flags & 8) == 0 )
        {
          if ( v12 )
            v19 = v12;
          else
            v19 = v18;
          v20 = v19;
          goto LABEL_39;
        }
        if ( v12 )
        {
          v22 = -[GCDAsyncUdpSocket isConnectedToAddress4:](self, "isConnectedToAddress4:", v12);
          if ( !v18 )
          {
            v25 = v12;
LABEL_56:
            v20 = objc_retain(v25);
            if ( (v22 & 1) == 0 )
            {
              v29 = 0;
              v30 = 1;
              goto LABEL_68;
            }
LABEL_57:
            if ( !self->receiveFilterBlock || (receiveFilterQueue = (NSObject *)self->receiveFilterQueue) == 0 )
            {
              -[GCDAsyncUdpSocket notifyDidReceiveData:fromAddress:withFilterContext:](
                self,
                "notifyDidReceiveData:fromAddress:withFilterContext:",
                v11,
                v20,
                0);
              objc_release(v20);
              v31 = self->flags;
              if ( (v31 & 0x20) == 0 )
              {
LABEL_70:
                self->flags = v31 & 0xFFFFFFCF;
                goto LABEL_75;
              }
LABEL_74:
              -[GCDAsyncUdpSocket doReceive](self, "doReceive", v34, v35, v36, v37, v38);
              goto LABEL_75;
            }
            *(_QWORD *)&v48.sa_len = 0;
            *(_QWORD *)&v48.sa_data[6] = &v48;
            v49 = 0x3032000000LL;
            v50 = sub_10022267C;
            v51 = sub_10022268C;
            v52 = 0;
            *(_QWORD *)v44 = 0;
            v45 = v44;
            v46 = 0x2020000000LL;
            v47 = 0;
            if ( self->receiveFilterAsync )
            {
              ++self->pendingFilterOperations;
              block[0] = _NSConcreteStackBlock;
              block[1] = 3254779904LL;
              block[2] = sub_10022B9BC;
              block[3] = &unk_10071E688;
              v43[1] = v44;
              block[4] = self;
              v27 = (id *)&v42;
              v42 = objc_retain(v11);
              v28 = (id *)v43;
              v43[0] = objc_retain(v20);
              v43[2] = &v48;
              dispatch_async(receiveFilterQueue, block);
              v29 = 0;
              v30 = 0;
            }
            else
            {
              v34 = _NSConcreteStackBlock;
              v35 = 3254779904LL;
              v36 = sub_10022BB5C;
              v37 = &unk_10071E688;
              v40[1] = v44;
              v38 = self;
              v32 = objc_retain(v11);
              v39 = v32;
              v33 = objc_retain(v20);
              v40[0] = v33;
              v40[2] = &v48;
              dispatch_sync(receiveFilterQueue, &v34);
              v29 = *((unsigned __int8 *)v45 + 24);
              if ( v29 == 1 )
                -[GCDAsyncUdpSocket notifyDidReceiveData:fromAddress:withFilterContext:](
                  self,
                  "notifyDidReceiveData:fromAddress:withFilterContext:",
                  v32,
                  v33,
                  *(_QWORD *)(*(_QWORD *)&v48.sa_data[6] + 40LL),
                  v34,
                  v35,
                  v36,
                  v37,
                  v38,
                  v39);
              v27 = (id *)&v39;
              v28 = (id *)v40;
              v30 = v29 ^ 1;
            }
            objc_release(*v28);
            objc_release(*v27);
            _Block_object_dispose(v44, 8);
            _Block_object_dispose(&v48, 8);
            objc_release(v52);
LABEL_68:
            objc_release(v20);
            v31 = self->flags;
            if ( (v31 & 0x20) == 0 )
            {
              if ( !v29 )
              {
                if ( v30 )
                  -[GCDAsyncUdpSocket doReceive](self, "doReceive");
                goto LABEL_75;
              }
              goto LABEL_70;
            }
            goto LABEL_74;
          }
          v23 = v12;
        }
        else
        {
          if ( !v18 )
          {
            v20 = 0;
            v19 = 0;
LABEL_39:
            v21 = objc_retain(v19);
            goto LABEL_57;
          }
          v22 = 1;
          v23 = v18;
        }
        v22 &= -[GCDAsyncUdpSocket isConnectedToAddress6:](self, "isConnectedToAddress6:", v18);
        v25 = v23;
        goto LABEL_56;
      }
      if ( *__error() != 35 )
      {
        v24 = objc_retainAutoreleasedReturnValue(
                -[GCDAsyncUdpSocket errnoErrorWithReason:](
                  self,
                  "errnoErrorWithReason:",
                  CFSTR("Error in recvfrom() function")));
        if ( v24 )
        {
          -[GCDAsyncUdpSocket closeWithError:](self, "closeWithError:", v24);
          objc_release(v24);
LABEL_75:
          objc_release(v18);
          objc_release(v12);
          objc_release(v11);
          return;
        }
        if ( (self->flags & 0x20) == 0 )
          goto LABEL_75;
        goto LABEL_74;
      }
LABEL_41:
      if ( !self->socket4FDBytesAvailable )
        -[GCDAsyncUdpSocket resumeReceive4Source](self, "resumeReceive4Source");
      if ( !self->socket6FDBytesAvailable )
        -[GCDAsyncUdpSocket resumeReceive6Source](self, "resumeReceive6Source");
      goto LABEL_75;
    }
LABEL_15:
    if ( self->socket4FD == -1 )
      goto LABEL_22;
    goto LABEL_16;
  }
  if ( self->socket6FDBytesAvailable )
  {
    if ( (flags & 8) == 0 )
      goto LABEL_22;
    goto LABEL_15;
  }
  -[GCDAsyncUdpSocket resumeReceive4Source](self, "resumeReceive4Source");
  if ( !self->socket6FDBytesAvailable )
    -[GCDAsyncUdpSocket resumeReceive6Source](self, "resumeReceive6Source");
}
