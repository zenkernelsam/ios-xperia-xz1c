// -[DLWTcpSocket lookupHost:port:completionHandler:] @ 0x1001611fc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket lookupHost:port:completionHandler:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  __int64 v6; // x21
  id v8; // x19
  void (__fastcall **v9)(id, _QWORD); // x20
  DLWTcpSocket *v10; // x0
  unsigned int v11; // w0
  DLWTcpSocket *v12; // x21
  DLWLwipRouteManager *v13; // x23
  DLWServer *v14; // x22
  id v15; // x0
  DLWTcpSocket *v16; // x22
  DLWServer *v17; // x23
  DLWLowSocket *v18; // x24
  OS_dispatch_queue *v19; // x25
  _QWORD v20[4]; // [xsp+8h] [xbp-78h] BYREF
  id v21; // [xsp+28h] [xbp-58h]
  id v22; // [xsp+30h] [xbp-50h]
  __int16 v23; // [xsp+38h] [xbp-48h]

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = (void (__fastcall **)(id, _QWORD))objc_retain(a5);
  if ( (unsigned __int64)objc_msgSend(v8, "length") > 3 )
  {
    if ( (unsigned int)objc_msgSend(v8, "containsString:", CFSTR(":")) )
    {
      v10 = (DLWTcpSocket *)objc_retainAutoreleasedReturnValue(
                              +[DLWSocketAddress mutableAddress6WithHost:port:](
                                &OBJC_CLASS___DLWSocketAddress,
                                "mutableAddress6WithHost:port:",
                                v8,
                                v6));
LABEL_8:
      v12 = v10;
      if ( !v10 )
      {
        v9[2](v9, 0);
LABEL_14:
        objc_release(v12);
        goto LABEL_15;
      }
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
      -[DLWLwipRouteManager handleAddress:server:completion:](v13, "handleAddress:server:completion:", v12, v14, v9);
      objc_release(v14);
      v15 = v13;
LABEL_13:
      objc_release(v15);
      goto LABEL_14;
    }
    v11 = (unsigned int)objc_msgSend(v8, "characterAtIndex:", (char *)objc_msgSend(v8, "length") - 1);
    if ( v11 > 0x7F )
    {
      if ( __maskrune(v11, 0x400u) )
        goto LABEL_7;
    }
    else if ( (_DefaultRuneLocale.__runetype[v11] & 0x400) != 0 )
    {
LABEL_7:
      v10 = (DLWTcpSocket *)objc_retainAutoreleasedReturnValue(
                              +[DLWSocketAddress mutableAddress4WithHost:port:](
                                &OBJC_CLASS___DLWSocketAddress,
                                "mutableAddress4WithHost:port:",
                                v8,
                                v6));
      goto LABEL_8;
    }
    v16 = objc_retain(self);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](v16, "server"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](v17, "lowSocket"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](v16, "delegateQueue"));
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_10016145C;
    v20[3] = &unk_10071CB68;
    v21 = v16;
    v22 = objc_retain(v9);
    v23 = v6;
    v12 = objc_retain(v16);
    -[DLWLowSocket lookup:type:queue:block:](v18, "lookup:type:queue:block:", v8, 0, v19, v20);
    objc_release(v19);
    objc_release(v18);
    objc_release(v17);
    objc_release(v22);
    v15 = v21;
    goto LABEL_13;
  }
  v9[2](v9, 0);
LABEL_15:
  objc_release(v9);
  objc_release(v8);
}
