// -[DLWTcpStream dequeueStream] @ 0x10017dad8
void __cdecl -[DLWTcpStream dequeueStream](DLWTcpStream *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWChainSocket *v4; // x20
  DLWTcpStream *v5; // x19
  NSObject *v6; // x20
  DLWTcpStream *v7; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-38h] BYREF
  id v9; // [xsp+28h] [xbp-18h]

  if ( (-[DLWBaseStream flags](self, "flags") & 0x300000) == 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x200080);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    objc_release(v3);
    if ( v3 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWChainSocket setDelegate:](v4, "setDelegate:", 0);
      objc_release(v4);
    }
    -[DLWTcpStream setRemainWriteLength:](self, "setRemainWriteLength:", 0);
    -[DLWTcpStream setRemainWriteData:](self, "setRemainWriteData:", 0);
    -[DLWTcpStream detachAndClosePCB](self, "detachAndClosePCB");
    v5 = objc_retain(self);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v5, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10017DC00;
    block[3] = &unk_100718448;
    v9 = v5;
    v7 = objc_retain(v5);
    dispatch_async(v6, block);
    objc_release(v6);
    objc_release(v9);
    objc_release(v7);
  }
}
