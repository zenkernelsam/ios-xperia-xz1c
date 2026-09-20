// -[GCDAsyncSocket connectWithAddress4:address6:error:] @ 0x100215250
bool __cdecl -[GCDAsyncSocket connectWithAddress4:address6:error:](GCDAsyncSocket *self, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x19
  id v9; // x20
  unsigned __int16 config; // w23
  int socket4FD; // w27
  int v12; // w8
  __int64 socket6FD; // x24
  void *v14; // x0
  void *v15; // x23
  id v16; // x22
  id v17; // x23
  unsigned int stateIndex; // w25
  dispatch_time_t v19; // x24
  NSObject *socketQueue; // x26
  bool v21; // w21
  _QWORD block[5]; // [xsp+8h] [xbp-88h] BYREF
  id v24; // [xsp+30h] [xbp-60h]
  int v25; // [xsp+38h] [xbp-58h]
  unsigned int v26; // [xsp+3Ch] [xbp-54h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  config = self->config;
  if ( v8 )
    self->socket4FD = -[GCDAsyncSocket createSocket:connectInterface:errPtr:](
                        self,
                        "createSocket:connectInterface:errPtr:",
                        2,
                        self->interfaceIndex,
                        a5);
  if ( v9 )
    self->socket6FD = -[GCDAsyncSocket createSocket:connectInterface:errPtr:](
                        self,
                        "createSocket:connectInterface:errPtr:",
                        30,
                        self->interfaceIndex,
                        a5);
  socket4FD = self->socket4FD;
  if ( socket4FD == -1 )
  {
    socket6FD = (unsigned int)self->socket6FD;
    if ( (_DWORD)socket6FD == -1 )
    {
      v21 = 0;
      goto LABEL_18;
    }
    if ( (config & 4) == 0 )
      goto LABEL_14;
    goto LABEL_10;
  }
  if ( (config & 4) != 0 )
  {
LABEL_10:
    socket6FD = (unsigned int)self->socket6FD;
    if ( socket4FD != -1 && (_DWORD)socket6FD == -1 )
    {
      v12 = -1;
      goto LABEL_13;
    }
LABEL_14:
    v14 = v9;
    v15 = v8;
    goto LABEL_15;
  }
  v12 = self->socket6FD;
LABEL_13:
  v14 = v8;
  v15 = v9;
  socket6FD = (unsigned int)self->socket4FD;
  socket4FD = v12;
LABEL_15:
  v16 = objc_retain(v14);
  v17 = objc_retain(v15);
  stateIndex = self->stateIndex;
  -[GCDAsyncSocket connectSocket:address:stateIndex:](
    self,
    "connectSocket:address:stateIndex:",
    socket6FD,
    v16,
    stateIndex);
  if ( v17 )
  {
    v19 = dispatch_time(0, (__int64)(self->alternateAddressDelay * 1000000000.0));
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10021542C;
    block[3] = &unk_100718920;
    block[4] = self;
    v25 = socket4FD;
    v24 = objc_retain(v17);
    v26 = stateIndex;
    dispatch_after(v19, socketQueue, block);
    objc_release(v24);
  }
  objc_release(v17);
  objc_release(v16);
  v21 = 1;
LABEL_18:
  objc_release(v9);
  objc_release(v8);
  return v21;
}
