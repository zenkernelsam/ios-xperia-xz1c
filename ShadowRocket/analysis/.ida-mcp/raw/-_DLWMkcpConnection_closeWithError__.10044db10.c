// -[DLWMkcpConnection closeWithError:] @ 0x10044db10
void __cdecl -[DLWMkcpConnection closeWithError:](DLWMkcpConnection *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMkcpConnectionDelegate *v5; // x21
  OS_dispatch_queue *v6; // x22
  OS_dispatch_source *v7; // x21
  OS_dispatch_source *v8; // x21
  OS_dispatch_source *v9; // x21
  OS_dispatch_source *v10; // x21
  OS_dispatch_source *v11; // x21
  OS_dispatch_source *v12; // x21
  int socketFD; // w0
  unsigned int v14; // w0
  __int64 v15; // x2
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v17; // [xsp+28h] [xbp-38h]
  DLWMkcpConnection *v18; // [xsp+30h] [xbp-30h]
  id v19; // [xsp+38h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( -[DLWMkcpConnection state](self, "state") != 6 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection delegate](self, "delegate"));
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_10044DD38;
      block[3] = &unk_100718890;
      v17 = objc_retain(v5);
      v18 = self;
      v19 = objc_retain(v4);
      dispatch_async((dispatch_queue_t)v6, block);
      objc_release(v6);
      -[DLWMkcpConnection setDelegate:](self, "setDelegate:", 0);
      objc_release(v19);
      objc_release(v17);
    }
    objc_release(v5);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection timer](self, "timer"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v8);
    objc_release(v8);
    -[DLWMkcpConnection setTimer:](self, "setTimer:", 0);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection connectTimer](self, "connectTimer"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection connectTimer](self, "connectTimer"));
    dispatch_source_cancel((dispatch_source_t)v10);
    objc_release(v10);
    -[DLWMkcpConnection setConnectTimer:](self, "setConnectTimer:", 0);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection source](self, "source"));
  objc_release(v11);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection source](self, "source"));
    dispatch_source_cancel((dispatch_source_t)v12);
    objc_release(v12);
    -[DLWMkcpConnection resumeSource](self, "resumeSource");
    -[DLWMkcpConnection setSource:](self, "setSource:", 0);
  }
  socketFD = self->socketFD;
  if ( socketFD != -1 )
  {
    close(socketFD);
    self->socketFD = -1;
  }
  v14 = -[DLWMkcpConnection state](self, "state");
  switch ( v14 )
  {
    case 0u:
      v15 = 1;
      goto LABEL_19;
    case 4u:
      v15 = 5;
      goto LABEL_19;
    case 2u:
      v15 = 3;
LABEL_19:
      -[DLWMkcpConnection setState:](self, "setState:", v15);
      break;
  }
  objc_release(v4);
}
