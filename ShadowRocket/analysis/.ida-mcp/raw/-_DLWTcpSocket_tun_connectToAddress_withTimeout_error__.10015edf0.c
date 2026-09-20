// -[DLWTcpSocket tun_connectToAddress:withTimeout:error:] @ 0x10015edf0
bool __cdecl -[DLWTcpSocket tun_connectToAddress:withTimeout:error:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        double a4,
        id *a5)
{
  id v7; // x21
  void *v8; // x19
  DLWTcpSocket *v9; // x20
  DLWLwipRouteManager *v10; // x21
  DLWServer *v11; // x22
  DLWTcpSocket *v12; // x20
  _QWORD v14[4]; // [xsp+0h] [xbp-60h] BYREF
  id v15; // [xsp+20h] [xbp-40h]
  DLWTcpSocket *v16; // [xsp+28h] [xbp-38h]

  self->nw_flags |= 1u;
  v7 = objc_retain(a3);
  -[DLWTcpSocket startConnectTimeout:](self, "startConnectTimeout:", a4);
  v8 = objc_msgSend(v7, "mutableCopy");
  objc_release(v7);
  v9 = objc_retain(self);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](v9, "server"));
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_10015EF14;
  v14[3] = &unk_10071C9E8;
  v15 = v9;
  v16 = v9;
  v12 = objc_retain(v9);
  -[DLWLwipRouteManager handleAddress:server:completion:](v10, "handleAddress:server:completion:", v8, v11, v14);
  objc_release(v11);
  objc_release(v10);
  objc_release(v15);
  objc_release(v12);
  objc_release(v8);
  return 1;
}
