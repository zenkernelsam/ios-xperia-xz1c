// -[DLWTcpStream mitmSSLHandshake] @ 0x10017deb8
void __cdecl -[DLWTcpStream mitmSSLHandshake](DLWTcpStream *self, SEL a2)
{
  DLWTcpStream *v2; // x19
  NSObject *v3; // x20
  DLWTcpStream *v4; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-38h] BYREF
  id v6; // [xsp+28h] [xbp-18h]

  v2 = objc_retain(self);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v2, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10017DF50;
  block[3] = &unk_100718448;
  v6 = v2;
  v4 = objc_retain(v2);
  dispatch_async(v3, block);
  objc_release(v3);
  objc_release(v6);
  objc_release(v4);
}
