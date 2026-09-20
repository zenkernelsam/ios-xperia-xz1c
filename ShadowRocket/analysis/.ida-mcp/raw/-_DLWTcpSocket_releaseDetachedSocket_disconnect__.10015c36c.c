// -[DLWTcpSocket releaseDetachedSocket:disconnect:] @ 0x10015c36c
void __cdecl -[DLWTcpSocket releaseDetachedSocket:disconnect:](DLWTcpSocket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w20
  id v5; // x0
  void *v6; // x19
  _QWORD v7[5]; // [xsp+8h] [xbp-68h] BYREF
  _QWORD v8[5]; // [xsp+30h] [xbp-40h] BYREF
  id v9; // [xsp+58h] [xbp-18h]

  v4 = a4;
  v5 = objc_retain(a3);
  if ( v5 )
  {
    v6 = v5;
    objc_msgSend(v5, "synchronouslySetDelegate:delegateQueue:", 0, 0);
    if ( v4 )
      objc_msgSend(v6, "disconnect");
    v8[0] = 0;
    v8[1] = v8;
    v8[2] = 0x3032000000LL;
    v8[3] = sub_10015C44C;
    v8[4] = sub_10015C45C;
    v9 = v6;
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_10015C464;
    v7[3] = &unk_100718B20;
    v7[4] = v8;
    objc_msgSend(v6, "asyncPerformBlock:", v7);
    _Block_object_dispose(v8, 8);
    objc_release(v9);
  }
}
