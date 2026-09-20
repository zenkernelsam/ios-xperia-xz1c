// -[DLWXHTTP1Socket tcpSocket:didConnectToHost:port:] @ 0x1000c7c38
void __cdecl -[DLWXHTTP1Socket tcpSocket:didConnectToHost:port:](
        DLWXHTTP1Socket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v6; // x19
  DLWXHTTPConfig *v7; // x21
  unsigned int v8; // w22
  DLWChainSocket *v9; // x21
  unsigned int v10; // w22
  __int64 v11; // x21
  DLWXHTTPSession *v12; // x21
  DLWMuxSessionDelegate *v13; // x22
  DLWXHTTPSession *v14; // x23

  v6 = objc_retain(a3);
  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v8 = -[DLWXHTTPConfig isStreamOne](v7, "isStreamOne");
    objc_release(v7);
    if ( v8 )
    {
      -[DLWXHTTP1Socket openStreamDownStream](self, "openStreamDownStream");
LABEL_7:
      v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v12, "delegate"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      -[DLWMuxSessionDelegate muxSession:didHandshakeWithStreamId:](
        v13,
        "muxSession:didHandshakeWithStreamId:",
        v14,
        -[DLWXHTTPSocket streamId](self, "streamId"));
      objc_release(v14);
      objc_release(v13);
      objc_release(v12);
      goto LABEL_8;
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
    v10 = -[DLWChainSocket isEqualSocket:](v9, "isEqualSocket:", v6);
    objc_release(v9);
    if ( v10 )
      -[DLWXHTTP1Socket openStreamDownStream](self, "openStreamDownStream");
    v11 = (unsigned int)-[DLWXHTTP1Socket step](self, "step") + 1;
    -[DLWXHTTP1Socket setStep:](self, "setStep:", v11);
    if ( (_DWORD)v11 == 2 )
      goto LABEL_7;
  }
LABEL_8:
  objc_release(v6);
}
