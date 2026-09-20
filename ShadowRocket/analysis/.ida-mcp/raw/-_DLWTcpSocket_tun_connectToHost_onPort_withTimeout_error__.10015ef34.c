// -[DLWTcpSocket tun_connectToHost:onPort:withTimeout:error:] @ 0x10015ef34
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTcpSocket tun_connectToHost:onPort:withTimeout:error:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        double a5,
        id *a6)
{
  __int64 v7; // x19
  id v9; // x21
  id v10; // x20
  _QWORD v12[4]; // [xsp+8h] [xbp-58h] BYREF
  id v13; // [xsp+28h] [xbp-38h]

  v7 = a4;
  self->nw_flags |= 1u;
  v9 = objc_retain(a3);
  -[DLWTcpSocket startConnectTimeout:](self, "startConnectTimeout:", a5);
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_10015F000;
  v12[3] = &unk_1007191B0;
  v13 = objc_retain(self);
  v10 = objc_retain(v13);
  objc_msgSend(v10, "lookupHost:port:completionHandler:", v9, v7, v12);
  objc_release(v9);
  objc_release(v13);
  objc_release(v10);
  return 1;
}
