// -[DLWTcpSocket tun_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:] @ 0x10015e850
void __cdecl -[DLWTcpSocket tun_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:](
        DLWTcpSocket *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        unsigned __int64 a7,
        signed __int64 a8)
{
  id v13; // x19
  NWTCPConnection *v14; // x25
  NWTCPConnection *v15; // x23
  _QWORD v16[4]; // [xsp+8h] [xbp-88h] BYREF
  id v17; // [xsp+28h] [xbp-68h]
  id v18[3]; // [xsp+30h] [xbp-60h] BYREF
  id location; // [xsp+48h] [xbp-48h] BYREF

  v13 = objc_retain(a5);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
  objc_release(v14);
  if ( v14 )
  {
    objc_initWeak(&location, self);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
    if ( !a7 )
      a7 = 4096;
    v16[0] = _NSConcreteStackBlock;
    v16[1] = 3254779904LL;
    v16[2] = sub_10015E9B0;
    v16[3] = &unk_10071C988;
    objc_copyWeak(v18, &location);
    v17 = objc_retain(v13);
    v18[1] = (id)a6;
    v18[2] = (id)a8;
    -[NWTCPConnection readMinimumLength:maximumLength:completionHandler:](
      v15,
      "readMinimumLength:maximumLength:completionHandler:",
      a3,
      a7,
      v16);
    objc_release(v15);
    objc_release(v17);
    objc_destroyWeak(v18);
    objc_destroyWeak(&location);
  }
  else
  {
    -[DLWTcpSocket tun_closeWithReason:](self, "tun_closeWithReason:", CFSTR("tun path status is not satisfied"));
  }
  objc_release(v13);
}
