// -[DLWTestStream closeWithReason:] @ 0x10005352c
void __cdecl -[DLWTestStream closeWithReason:](DLWTestStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22
  DLWBackend *v7; // x21
  DLWChainSocket *v8; // x21
  DLWTestStream *v9; // x21
  id WeakRetained; // x21
  DLWTestStream *v11; // x20
  DLWTestStream *v12; // x22
  _QWORD *v13; // x23
  NSObject *v14; // x22
  NSObject *v15; // x22
  DLWTestStream *v16; // x20
  _QWORD block[4]; // [xsp+18h] [xbp-98h] BYREF
  id v18; // [xsp+38h] [xbp-78h]
  _QWORD v19[4]; // [xsp+40h] [xbp-70h] BYREF
  id v20; // [xsp+60h] [xbp-50h]
  id v21; // [xsp+68h] [xbp-48h]

  v4 = objc_retain(a3);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x80) == 0 )
  {
    if ( objc_msgSend(v4, "length") && byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("%@ close reason => %@"), v6, v4);
      objc_release(v6);
      objc_release(v5);
    }
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x80);
    -[DLWTestStream cancelTimer](self, "cancelTimer");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    -[DLWBackend setDelegate:](v7, "setDelegate:", 0);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWChainSocket setDelegate:](v8, "setDelegate:", 0);
    objc_release(v8);
    -[DLWBaseStream teardown:](self, "teardown:", 1);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTestStream closingSelfRetain](self, "closingSelfRetain"));
    objc_release(v9);
    if ( !v9 )
      -[DLWTestStream setClosingSelfRetain:](self, "setClosingSelfRetain:", self);
    WeakRetained = objc_loadWeakRetained((id *)&self->_delegate);
    v11 = objc_retain(self);
    if ( WeakRetained )
    {
      v19[0] = _NSConcreteStackBlock;
      v19[1] = 3254779904LL;
      v19[2] = sub_1000537B8;
      v19[3] = &unk_1007186A0;
      v20 = objc_retain(WeakRetained);
      v12 = objc_retain(v11);
      v21 = v12;
      v13 = objc_retainBlock(v19);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v12, "queue"));
      dispatch_async(v14, v13);
      objc_release(v14);
      objc_release(v13);
      objc_release(v21);
      objc_release(v20);
    }
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v11, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10005383C;
    block[3] = &unk_100718448;
    v18 = v11;
    v16 = objc_retain(v11);
    dispatch_async(v15, block);
    objc_release(v15);
    objc_release(v18);
    objc_release(v16);
    objc_release(WeakRetained);
  }
  objc_release(v4);
}
