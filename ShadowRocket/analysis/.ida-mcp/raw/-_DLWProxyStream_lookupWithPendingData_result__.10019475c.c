// -[DLWProxyStream lookupWithPendingData:result:] @ 0x10019475c
void __cdecl -[DLWProxyStream lookupWithPendingData:result:](DLWProxyStream *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSString *v8; // x22
  DLWNetworkUsage *v9; // x0
  void *v10; // x22
  void *v11; // x22
  NSMutableData *v12; // x22
  NSMutableData *v13; // x22
  NSUInteger v14; // x23
  id *v15; // x22
  id v16; // x0
  NSMutableData *v17; // x22
  NSMutableData *v18; // x22
  NSUInteger v19; // x23
  NSString *v20; // x22
  DLWNetworkUsage *v21; // x21
  _QWORD v22[4]; // [xsp+8h] [xbp-108h] BYREF
  id v23; // [xsp+28h] [xbp-E8h]
  id v24; // [xsp+30h] [xbp-E0h] BYREF
  _QWORD v25[4]; // [xsp+38h] [xbp-D8h] BYREF
  id v26; // [xsp+58h] [xbp-B8h]
  id v27; // [xsp+60h] [xbp-B0h] BYREF
  _QWORD v28[4]; // [xsp+68h] [xbp-A8h] BYREF
  id v29; // [xsp+88h] [xbp-88h]
  id v30; // [xsp+90h] [xbp-80h] BYREF
  _QWORD v31[4]; // [xsp+98h] [xbp-78h] BYREF
  DLWNetworkUsage *v32; // [xsp+B8h] [xbp-58h]
  DLWProxyStream *v33; // [xsp+C0h] [xbp-50h]
  id location; // [xsp+C8h] [xbp-48h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  objc_initWeak(&location, self);
  if ( !(unsigned int)objc_msgSend(v7, "isReject") )
  {
    if ( (unsigned int)objc_msgSend(v7, "isRedirect") )
    {
      -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v7);
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
      -[DLWProxyStream redirect:](self, "redirect:", v8);
LABEL_5:
      v9 = (DLWNetworkUsage *)v8;
LABEL_8:
      objc_release(v9);
      goto LABEL_9;
    }
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
    objc_release(v10);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
      v31[0] = _NSConcreteStackBlock;
      v31[1] = 3254779904LL;
      v31[2] = sub_100194C3C;
      v31[3] = &unk_10071D200;
      v32 = (DLWNetworkUsage *)objc_retain(v6);
      v33 = self;
      -[DLWScriptStream rewriteRequestWithUrl:block:](self, "rewriteRequestWithUrl:block:", v11, v31);
      objc_release(v11);
      v28[0] = _NSConcreteStackBlock;
      v28[1] = 3254779904LL;
      v28[2] = sub_100194CD0;
      v28[3] = &unk_100718F80;
      objc_copyWeak(&v30, &location);
      v29 = objc_retain(v7);
      -[DLWScriptStream scriptRequestWithBlock:](self, "scriptRequestWithBlock:", v28);
      objc_release(v29);
      objc_destroyWeak(&v30);
      v9 = v32;
      goto LABEL_8;
    }
    if ( (unsigned int)objc_msgSend(v7, "isVpn") )
    {
      if ( (-[DLWBaseStream flags](self, "flags") & 0x1800) != 0 )
      {
        -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v6);
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
        -[NSMutableData rewriteRequestWithHost:path:hop:](
          v12,
          "rewriteRequestWithHost:path:hop:",
          0,
          0,
          -[DLWScriptStream hasHopRequest](self, "hasHopRequest"));
        objc_release(v12);
      }
      v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
      v14 = -[NSMutableData length](v13, "length");
      objc_release(v13);
      if ( v14 )
      {
        v25[0] = _NSConcreteStackBlock;
        v25[1] = 3254779904LL;
        v25[2] = sub_100194DEC;
        v25[3] = &unk_100718F80;
        v15 = (id *)v25;
        objc_copyWeak(&v27, &location);
        v26 = objc_retain(v7);
        -[DLWScriptStream scriptRequestWithBlock:](self, "scriptRequestWithBlock:", v25);
        v16 = v26;
LABEL_19:
        objc_release(v16);
        objc_destroyWeak(v15 + 5);
        goto LABEL_9;
      }
      if ( !(unsigned int)objc_msgSend(v7, "needsResolve") )
      {
        -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v7);
        v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
        -[DLWScriptStream connectToProxyHost:onPort:result:](
          self,
          "connectToProxyHost:onPort:result:",
          v8,
          -[DLWScriptStream port](self, "port"),
          v7);
        goto LABEL_5;
      }
    }
    else
    {
      if ( (-[DLWBaseStream flags](self, "flags") & 0x1800) != 0 )
      {
        -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v6);
        v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
        -[NSMutableData rewriteRequestWithHost:path:hop:](
          v17,
          "rewriteRequestWithHost:path:hop:",
          0,
          0,
          -[DLWScriptStream hasHopRequest](self, "hasHopRequest"));
        objc_release(v17);
      }
      v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
      v19 = -[NSMutableData length](v18, "length");
      objc_release(v18);
      if ( v19 )
      {
        v22[0] = _NSConcreteStackBlock;
        v22[1] = 3254779904LL;
        v22[2] = sub_100194F44;
        v22[3] = &unk_100718F80;
        v15 = (id *)v22;
        objc_copyWeak(&v24, &location);
        v23 = objc_retain(v7);
        -[DLWScriptStream scriptRequestWithBlock:](self, "scriptRequestWithBlock:", v22);
        v16 = v23;
        goto LABEL_19;
      }
      if ( !(unsigned int)objc_msgSend(v7, "needsResolve") )
      {
        -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v7);
        v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
        -[DLWScriptStream lookupHost:port:](self, "lookupHost:port:", v20, -[DLWScriptStream port](self, "port"));
        objc_release(v20);
        v21 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage direct](v21, "direct");
        v9 = v21;
        goto LABEL_8;
      }
    }
    objc_msgSend(v7, "pauseIfNeeded");
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    -[DLWScriptStream asyncLookupHost:port:](self, "asyncLookupHost:port:", v8, -[DLWScriptStream port](self, "port"));
    goto LABEL_5;
  }
  -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v7);
  -[DLWProxyStream rejectWithResult:](self, "rejectWithResult:", v7);
LABEL_9:
  objc_destroyWeak(&location);
  objc_release(v7);
  objc_release(v6);
}
