// -[DLWTcpSocket tun_writeData:withTimeout:tag:] @ 0x10015eb8c
void __cdecl -[DLWTcpSocket tun_writeData:withTimeout:tag:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v7; // x19
  NWTCPConnection *v8; // x22
  NWTCPConnection *v9; // x21
  _QWORD v10[4]; // [xsp+8h] [xbp-58h] BYREF
  id v11[2]; // [xsp+28h] [xbp-38h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
  objc_release(v8);
  if ( v8 )
  {
    objc_initWeak(&location, self);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3254779904LL;
    v10[2] = sub_10015ECAC;
    v10[3] = &unk_10071C9B8;
    objc_copyWeak(v11, &location);
    v11[1] = (id)a5;
    -[NWTCPConnection write:completionHandler:](v9, "write:completionHandler:", v7, v10);
    objc_release(v9);
    objc_destroyWeak(v11);
    objc_destroyWeak(&location);
  }
  else
  {
    -[DLWTcpSocket tun_closeWithReason:](self, "tun_closeWithReason:", CFSTR("tun path status is not satisfied"));
  }
  objc_release(v7);
}
