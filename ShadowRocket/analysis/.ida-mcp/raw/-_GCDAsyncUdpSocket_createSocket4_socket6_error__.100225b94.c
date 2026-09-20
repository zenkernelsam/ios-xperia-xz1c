// -[GCDAsyncUdpSocket createSocket4:socket6:error:] @ 0x100225b94
bool __cdecl -[GCDAsyncUdpSocket createSocket4:socket6:error:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        bool a3,
        bool a4,
        id *a5)
{
  _BOOL4 v5; // w21
  _BOOL4 v6; // w22
  _QWORD *v8; // x0
  __int64 (__fastcall **v9)(_QWORD, _QWORD); // x19
  int v10; // w0
  int v11; // w0
  bool v12; // w21
  int socket4FD; // w0
  _QWORD v15[6]; // [xsp+0h] [xbp-50h] BYREF

  v5 = a4;
  v6 = a3;
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_100225CA0;
  v15[3] = &unk_10071E538;
  v15[4] = self;
  v15[5] = a5;
  v8 = objc_retainBlock(v15);
  v9 = (__int64 (__fastcall **)(_QWORD, _QWORD))v8;
  if ( v6 )
  {
    v10 = ((__int64 (__fastcall *)(_QWORD *, __int64))v8[2])(v8, 2);
    self->socket4FD = v10;
    if ( v10 == -1 )
      goto LABEL_12;
  }
  if ( v5 )
  {
    v11 = v9[2](v9, 30);
    self->socket6FD = v11;
    if ( v11 == -1 )
    {
      socket4FD = self->socket4FD;
      if ( socket4FD != -1 )
      {
        close(socket4FD);
        v12 = 0;
        self->socket4FD = -1;
        goto LABEL_13;
      }
LABEL_12:
      v12 = 0;
      goto LABEL_13;
    }
  }
  if ( v6 )
    -[GCDAsyncUdpSocket setupSendAndReceiveSourcesForSocket4](self, "setupSendAndReceiveSourcesForSocket4");
  if ( v5 )
    -[GCDAsyncUdpSocket setupSendAndReceiveSourcesForSocket6](self, "setupSendAndReceiveSourcesForSocket6");
  self->flags |= 1u;
  v12 = 1;
LABEL_13:
  objc_release(v9);
  return v12;
}
