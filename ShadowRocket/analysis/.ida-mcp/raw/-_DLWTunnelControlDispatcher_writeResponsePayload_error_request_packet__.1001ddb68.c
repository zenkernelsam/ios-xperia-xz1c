// -[DLWTunnelControlDispatcher writeResponsePayload:error:request:packet:] @ 0x1001ddb68 size=0x148
void __cdecl -[DLWTunnelControlDispatcher writeResponsePayload:error:request:packet:](
        DLWTunnelControlDispatcher *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x22
  id v13; // x25
  id v14; // x23
  id v15; // x24
  id v16; // x0
  id v17; // x4
  void *v18; // x25

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a6);
  v13 = objc_retain(a5);
  v14 = objc_retainAutoreleasedReturnValue(
          +[DLWTunnelControlMessage actionFromMessage:](
            &OBJC_CLASS___DLWTunnelControlMessage,
            "actionFromMessage:",
            v13));
  v15 = objc_retainAutoreleasedReturnValue(
          +[DLWTunnelControlMessage messageIdFromMessage:](
            &OBJC_CLASS___DLWTunnelControlMessage,
            "messageIdFromMessage:",
            v13));
  objc_release(v13);
  if ( objc_msgSend(v11, "length") )
  {
    v16 = objc_retainAutoreleasedReturnValue(
            +[DLWTunnelControlMessage errorDataWithAction:messageId:error:](
              &OBJC_CLASS___DLWTunnelControlMessage,
              "errorDataWithAction:messageId:error:",
              v14,
              v15,
              v11));
  }
  else
  {
    if ( v10 )
      v17 = v10;
    else
      v17 = (id)__NSDictionary0__;
    v16 = objc_retainAutoreleasedReturnValue(
            +[DLWTunnelControlMessage responseDataWithAction:messageId:payload:](
              &OBJC_CLASS___DLWTunnelControlMessage,
              "responseDataWithAction:messageId:payload:",
              v14,
              v15,
              v17));
  }
  v18 = v16;
  -[DLWTunnelControlDispatcher writeData:packet:](self, "writeData:packet:", v16, v12);
  objc_release(v12);
  objc_release(v18);
  objc_release(v15);
  objc_release(v14);
  objc_release(v11);
  objc_release(v10);
}