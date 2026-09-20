// -[DLWTcpSocket lookupHostForLwipSocket:port:completionHandler:] @ 0x100160f50
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket lookupHostForLwipSocket:port:completionHandler:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  __int64 v6; // x21
  id v8; // x19
  void (__fastcall **v9)(id, id); // x20
  DLWTcpSocket *v10; // x0
  unsigned int v11; // w0
  DLWTcpSocket *v12; // x21
  DLWTcpSocket *v13; // x22
  DLWServer *v14; // x23
  DLWLowSocket *v15; // x24
  OS_dispatch_queue *v16; // x25
  _QWORD v17[4]; // [xsp+8h] [xbp-78h] BYREF
  id v18; // [xsp+28h] [xbp-58h]
  id v19; // [xsp+30h] [xbp-50h]
  __int16 v20; // [xsp+38h] [xbp-48h]

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = (void (__fastcall **)(id, id))objc_retain(a5);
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
      v9[2](v9, v10);
LABEL_9:
      objc_release(v12);
      goto LABEL_10;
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
    v13 = objc_retain(self);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](v13, "server"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](v14, "lowSocket"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](v13, "delegateQueue"));
    v17[0] = _NSConcreteStackBlock;
    v17[1] = 3254779904LL;
    v17[2] = sub_10016115C;
    v17[3] = &unk_10071CB68;
    v18 = v13;
    v19 = objc_retain(v9);
    v20 = v6;
    v12 = objc_retain(v13);
    -[DLWLowSocket lookup:type:queue:block:](v15, "lookup:type:queue:block:", v8, 0, v16, v17);
    objc_release(v16);
    objc_release(v15);
    objc_release(v14);
    objc_release(v19);
    objc_release(v18);
    goto LABEL_9;
  }
  v9[2](v9, 0);
LABEL_10:
  objc_release(v9);
  objc_release(v8);
}
