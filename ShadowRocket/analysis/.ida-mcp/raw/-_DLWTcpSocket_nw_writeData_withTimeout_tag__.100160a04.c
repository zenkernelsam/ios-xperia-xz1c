// -[DLWTcpSocket nw_writeData:withTimeout:tag:] @ 0x100160a04
void __cdecl -[DLWTcpSocket nw_writeData:withTimeout:tag:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v7; // x19
  OS_nw_connection *v8; // x22
  unsigned int v9; // w23
  const void *v10; // x22
  void *v11; // x24
  OS_dispatch_queue *v12; // x23
  NSObject *v13; // x22
  OS_nw_connection *v14; // x20
  NSDictionary *v15; // x21
  NSError *v16; // x22
  _QWORD completion[4]; // [xsp+8h] [xbp-C8h] BYREF
  id v18[2]; // [xsp+28h] [xbp-A8h] BYREF
  id location; // [xsp+38h] [xbp-98h] BYREF
  _QWORD destructor[4]; // [xsp+40h] [xbp-90h] BYREF
  id v21; // [xsp+60h] [xbp-70h]
  NSErrorUserInfoKey v22; // [xsp+68h] [xbp-68h] BYREF
  const __CFString *v23; // [xsp+70h] [xbp-60h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
  if ( v8 && (v9 = -[DLWTcpSocket status](self, "status"), objc_release(v8), v9 == 1) )
  {
    v10 = objc_msgSend(objc_retainAutorelease(v7), "bytes");
    v11 = objc_msgSend(v7, "length");
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
    destructor[0] = _NSConcreteStackBlock;
    destructor[1] = 3254779904LL;
    destructor[2] = sub_100160C94;
    destructor[3] = &unk_100718448;
    v21 = objc_retain(v7);
    v13 = dispatch_data_create(v10, (size_t)v11, (dispatch_queue_t)v12, destructor);
    objc_release(v12);
    objc_initWeak(&location, self);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
    completion[0] = _NSConcreteStackBlock;
    completion[1] = 3254779904LL;
    completion[2] = sub_100160CB4;
    completion[3] = &unk_10071CB38;
    objc_copyWeak(v18, &location);
    v18[1] = (id)a5;
    nw_connection_send((nw_connection_t)v14, v13, _nw_content_context_default_message, 1, completion);
    objc_release(v14);
    objc_destroyWeak(v18);
    objc_destroyWeak(&location);
    objc_release(v13);
    v15 = (NSDictionary *)v21;
  }
  else
  {
    v22 = NSLocalizedDescriptionKey;
    v23 = CFSTR("nw path status is not satisfied");
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              &v23,
              &v22,
              1));
    v16 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("GCDAsyncSocketErrorDomain"),
              7,
              v15));
    -[DLWTcpSocket nw_closeWithError:](self, "nw_closeWithError:", v16);
    objc_release(v16);
  }
  objc_release(v15);
  objc_release(v7);
}
