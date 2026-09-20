// -[DLWTunnelControlChannel udpSocket:didReceiveData:fromAddress:withFilterContext:] @ 0x1001dd6b0 size=0x244
void __cdecl -[DLWTunnelControlChannel udpSocket:didReceiveData:fromAddress:withFilterContext:](
        DLWTunnelControlChannel *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v8; // x19
  DLWTunnelControlMessage *v9; // x20
  id v10; // x21
  NSMutableDictionary *v11; // x24
  void *v12; // x23
  NSMutableDictionary *v13; // x24
  __CFString *v14; // x0
  __CFString *v15; // x26
  __CFString *v16; // x25
  id v17; // x24
  __CFString *v18; // x0
  __CFString *v19; // x24
  void *v20; // x26
  void *v21; // x27
  NSMutableDictionary *v22; // x22
  void *v23; // x26

  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWTunnelControlMessage messageWithData:](&OBJC_CLASS___DLWTunnelControlMessage, "messageWithData:", a4));
  v10 = objc_retainAutoreleasedReturnValue(
          +[DLWTunnelControlMessage messageIdFromMessage:](
            &OBJC_CLASS___DLWTunnelControlMessage,
            "messageIdFromMessage:",
            v9));
  if ( objc_msgSend(v10, "length") )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel pendingRequests](self, "pendingRequests"));
    v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v10));
    objc_release(v11);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel pendingRequests](self, "pendingRequests"));
      -[NSMutableDictionary removeObjectForKey:](v13, "removeObjectForKey:", v10);
      objc_release(v13);
      if ( +[DLWTunnelControlMessage isSuccessMessage:](&OBJC_CLASS___DLWTunnelControlMessage, "isSuccessMessage:", v9) )
      {
        v14 = (__CFString *)objc_retainAutoreleasedReturnValue(
                              +[DLWTunnelControlMessage payloadFromMessage:](
                                &OBJC_CLASS___DLWTunnelControlMessage,
                                "payloadFromMessage:",
                                v9));
        v15 = v14;
        if ( !v14 )
          v14 = (__CFString *)__NSDictionary0__;
        v16 = objc_retain(v14);
        v17 = 0;
      }
      else
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlMessage objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("error")));
        v19 = v18;
        if ( !v18 )
          v18 = CFSTR("Tunnel control request failed");
        v15 = objc_retain(v18);
        objc_release(v19);
        v17 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel errorWithCode:description:](self, "errorWithCode:description:", -4, v15));
        v16 = 0;
      }
      objc_release(v15);
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "completion"));
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "callbackQueue"));
      -[DLWTunnelControlChannel invokeCompletion:queue:payload:error:](
        self,
        "invokeCompletion:queue:payload:error:",
        v20,
        v21,
        v16,
        v17);
      objc_release(v21);
      objc_release(v20);
      v22 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel pendingRequests](self, "pendingRequests"));
      v23 = -[NSMutableDictionary count](v22, "count");
      objc_release(v22);
      if ( v23 )
        objc_msgSend(v8, "receiveOnce:", 0);
      objc_release(v16);
      objc_release(v17);
    }
    objc_release(v12);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}