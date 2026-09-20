// -[DLWTcpSocket nw_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:] @ 0x1001604f8
void __cdecl -[DLWTcpSocket nw_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:](
        DLWTcpSocket *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        unsigned __int64 a7,
        signed __int64 a8)
{
  uint32_t v11; // w20
  id v13; // x19
  OS_nw_connection *v14; // x25
  unsigned int v15; // w26
  OS_nw_connection *v16; // x22
  NSDictionary *v17; // x20
  NSError *v18; // x21
  _QWORD v19[4]; // [xsp+0h] [xbp-A0h] BYREF
  id v20; // [xsp+20h] [xbp-80h]
  id v21[3]; // [xsp+28h] [xbp-78h] BYREF
  id location; // [xsp+40h] [xbp-60h] BYREF
  NSErrorUserInfoKey v23; // [xsp+48h] [xbp-58h] BYREF
  const __CFString *v24; // [xsp+50h] [xbp-50h] BYREF

  v11 = a3;
  v13 = objc_retain(a5);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
  if ( v14 && (v15 = -[DLWTcpSocket status](self, "status"), objc_release(v14), v15 == 1) )
  {
    objc_initWeak(&location, self);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
    if ( !a7 )
      LODWORD(a7) = 4096;
    v19[0] = _NSConcreteStackBlock;
    v19[1] = 3254779904LL;
    v19[2] = sub_100160718;
    v19[3] = &unk_10071CB08;
    objc_copyWeak(v21, &location);
    v20 = objc_retain(v13);
    v21[1] = (id)a6;
    v21[2] = (id)a8;
    nw_connection_receive((nw_connection_t)v16, v11, a7, v19);
    objc_release(v16);
    objc_release(v20);
    objc_destroyWeak(v21);
    objc_destroyWeak(&location);
  }
  else
  {
    v23 = NSLocalizedDescriptionKey;
    v24 = CFSTR("nw path status is not satisfied");
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              &v24,
              &v23,
              1));
    v18 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("GCDAsyncSocketErrorDomain"),
              7,
              v17));
    -[DLWTcpSocket nw_closeWithError:](self, "nw_closeWithError:", v18);
    objc_release(v18);
    objc_release(v17);
  }
  objc_release(v13);
}
