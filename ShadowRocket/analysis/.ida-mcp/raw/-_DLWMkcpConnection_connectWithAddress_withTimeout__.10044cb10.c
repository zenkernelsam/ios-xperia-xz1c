// -[DLWMkcpConnection connectWithAddress:withTimeout:] @ 0x10044cb10
bool __cdecl -[DLWMkcpConnection connectWithAddress:withTimeout:](DLWMkcpConnection *self, SEL a2, id a3, double a4)
{
  id v6; // x19
  const sockaddr *v7; // x22
  int v8; // w21
  DLWMkcpConnectionDelegate *v9; // x21
  OS_dispatch_queue *v10; // x22
  bool v11; // w20
  __int64 v12; // x2
  const __CFString *v13; // x3
  id v14; // x21
  __int64 v15; // x2
  const __CFString *v16; // x3
  _QWORD block[4]; // [xsp+10h] [xbp-80h] BYREF
  id v19; // [xsp+30h] [xbp-60h]
  DLWMkcpConnection *v20; // [xsp+38h] [xbp-58h]
  id v21; // [xsp+40h] [xbp-50h]
  int v22; // [xsp+48h] [xbp-48h] BYREF
  int v23; // [xsp+4Ch] [xbp-44h] BYREF

  v6 = objc_retain(a3);
  v7 = (const sockaddr *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v8 = socket(v7->sa_family, 2, 0);
  if ( fcntl(v8, 4, 4) < 0 )
  {
    close(v8);
    v12 = (unsigned int)*__error();
    v13 = CFSTR("fcntl error");
  }
  else
  {
    v23 = 1;
    if ( setsockopt(v8, 0xFFFF, 4, &v23, 4u) != -1 )
    {
      v22 = 1;
      if ( setsockopt(v8, 0xFFFF, 4130, &v22, 4u) == -1 )
      {
        close(v8);
        v15 = (unsigned int)*__error();
        v16 = CFSTR("Error disabling sigpipe (setsockopt)");
      }
      else
      {
        -[DLWMkcpConnection startConnectTimeout:](self, "startConnectTimeout:", a4);
        if ( (connect(v8, v7, v7->sa_len) & 0x80000000) == 0 )
        {
          -[DLWMkcpConnection endConnectTimeout](self, "endConnectTimeout");
          self->socketFD = v8;
          -[DLWMkcpConnection setupReadEvent](self, "setupReadEvent");
          -[DLWMkcpConnection setupDataTimer](self, "setupDataTimer");
          v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection delegate](self, "delegate"));
          if ( v9 )
          {
            v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
            block[0] = _NSConcreteStackBlock;
            block[1] = 3254779904LL;
            block[2] = sub_10044CD88;
            block[3] = &unk_100718890;
            v9 = objc_retain(v9);
            v19 = v9;
            v20 = self;
            v21 = objc_retain(v6);
            dispatch_async((dispatch_queue_t)v10, block);
            objc_release(v10);
            objc_release(v21);
            objc_release(v19);
          }
          v11 = 1;
          goto LABEL_14;
        }
        close(v8);
        v15 = (unsigned int)*__error();
        v16 = CFSTR("connect error");
      }
      v9 = (DLWMkcpConnectionDelegate *)objc_retainAutoreleasedReturnValue(
                                          -[DLWMkcpConnection errorWithErrno:reason:](
                                            self,
                                            "errorWithErrno:reason:",
                                            v15,
                                            v16));
      -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v9);
      v11 = 0;
LABEL_14:
      objc_release(v9);
      goto LABEL_15;
    }
    close(v8);
    v12 = (unsigned int)*__error();
    v13 = CFSTR("Error disabling reuseaddr (setsockopt)");
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection errorWithErrno:reason:](self, "errorWithErrno:reason:", v12, v13));
  -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v14);
  objc_release(v14);
  v11 = 0;
LABEL_15:
  objc_release(v6);
  return v11;
}
