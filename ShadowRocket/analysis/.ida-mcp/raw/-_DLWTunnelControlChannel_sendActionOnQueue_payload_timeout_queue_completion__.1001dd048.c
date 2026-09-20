// -[DLWTunnelControlChannel sendActionOnQueue:payload:timeout:queue:completion:] @ 0x1001dd048 size=0x2ac
void __cdecl -[DLWTunnelControlChannel sendActionOnQueue:payload:timeout:queue:completion:](
        DLWTunnelControlChannel *self,
        SEL a2,
        id a3,
        id a4,
        double a5,
        id a6,
        id a7)
{
  id v12; // x24
  id v13; // x23
  id v14; // x26
  id v15; // x22
  id v16; // x19
  id v17; // x20
  __int64 v18; // x1
  id v19; // x22
  void *v20; // x25
  NSMutableDictionary *v21; // x23
  GCDAsyncUdpSocket *v22; // x23
  NSData *v23; // x24
  double v24; // d0
  dispatch_time_t v25; // x23
  OS_dispatch_queue *v26; // x24
  void *v27; // x0
  _QWORD v28[5]; // [xsp+0h] [xbp-90h] BYREF
  id v29; // [xsp+28h] [xbp-68h]

  v12 = objc_retain(a7);
  v13 = objc_retain(a6);
  v14 = objc_retain(a4);
  v15 = objc_retain(a3);
  v16 = +[DLWTunnelControlMessage newMessageId](&OBJC_CLASS___DLWTunnelControlMessage, "newMessageId");
  v17 = objc_retainAutoreleasedReturnValue(
          +[DLWTunnelControlMessage requestDataWithAction:payload:messageId:](
            &OBJC_CLASS___DLWTunnelControlMessage,
            "requestDataWithAction:payload:messageId:",
            v15,
            v14,
            v16));
  objc_release(v14);
  objc_release(v15);
  if ( objc_msgSend(v17, "length") )
  {
    -[DLWTunnelControlChannel ensureSocketOnQueue](self, "ensureSocketOnQueue");
    -[DLWTunnelControlChannel updateAddress](self, "updateAddress");
    v19 = (id)objc_opt_new(&OBJC_CLASS___DLWTunnelControlPendingRequest, v18);
    v20 = objc_msgSend(v12, "copy");
    objc_release(v12);
    objc_msgSend(v19, "setCompletion:", v20);
    objc_release(v20);
    objc_msgSend(v19, "setCallbackQueue:", v13);
    objc_release(v13);
    v21 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel pendingRequests](self, "pendingRequests"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v21, "setObject:forKeyedSubscript:", v19, v16);
    objc_release(v21);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel socket](self, "socket"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel address](self, "address"));
    -[GCDAsyncUdpSocket sendData:toAddress:withTimeout:tag:](
      v22,
      "sendData:toAddress:withTimeout:tag:",
      v17,
      v23,
      0,
      -1.0);
    objc_release(v23);
    objc_release(v22);
    v24 = a5 * 1000000000.0;
    if ( a5 <= 0.0 )
      v24 = 2000000000.0;
    v25 = dispatch_time(0, (__int64)v24);
    v26 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel queue](self, "queue"));
    v28[0] = _NSConcreteStackBlock;
    v28[1] = 3254779904LL;
    v28[2] = sub_1001DD2F4;
    v28[3] = &unk_1007186A0;
    v28[4] = self;
    v29 = objc_retain(v16);
    dispatch_after(v25, (dispatch_queue_t)v26, v28);
    objc_release(v26);
    v27 = v29;
  }
  else
  {
    v19 = objc_retainAutoreleasedReturnValue(
            -[DLWTunnelControlChannel errorWithCode:description:](
              self,
              "errorWithCode:description:",
              -1,
              CFSTR("Invalid tunnel control request")));
    -[DLWTunnelControlChannel invokeCompletion:queue:payload:error:](
      self,
      "invokeCompletion:queue:payload:error:",
      v12,
      v13,
      0,
      v19);
    objc_release(v12);
    v27 = v13;
  }
  objc_release(v27);
  objc_release(v19);
  objc_release(v17);
  objc_release(v16);
}