// -[DLWXHTTP1Socket tcpSocketDidDisconnect:withError:] @ 0x1000c8014
void __cdecl -[DLWXHTTP1Socket tcpSocketDidDisconnect:withError:](DLWXHTTP1Socket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWXHTTPConfig *v6; // x21
  unsigned int v7; // w22
  DLWChainSocket *v8; // x21
  DLWChainSocket *v9; // x21
  DLWChainSocket *v10; // x21
  DLWChainSocket *v11; // x21
  unsigned int v12; // w22
  DLWChainSocket *v13; // x21
  DLWChainSocket *v14; // x21
  DLWChainSocket *v15; // x21
  DLWXHTTPSession *v16; // x21
  DLWMuxSessionDelegate *v17; // x22
  DLWXHTTPSession *v18; // x23
  DLWChainSocket *v19; // x21
  DLWChainSocket *v20; // x21
  DLWChainSocket *v21; // x21

  v5 = objc_retain(a3);
  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v7 = -[DLWXHTTPConfig isStreamOne](v6, "isStreamOne");
    objc_release(v6);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
      objc_release(v8);
      if ( v8 )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
        -[DLWChainSocket setDelegate:](v9, "setDelegate:", 0);
        objc_release(v9);
        v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
        -[DLWChainSocket removeSocket:](v10, "removeSocket:", v5);
        objc_release(v10);
        -[DLWXHTTP1Socket setUpload:](self, "setUpload:", 0);
      }
LABEL_8:
      v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v16, "delegate"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
        v17,
        "muxSession:didDisconnectWithStreamId:",
        v18,
        -[DLWXHTTPSocket streamId](self, "streamId"));
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
      goto LABEL_9;
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
    v12 = -[DLWChainSocket isEqualSocket:](v11, "isEqualSocket:", v5);
    objc_release(v11);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
      objc_release(v13);
      if ( v13 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
        -[DLWChainSocket setDelegate:](v14, "setDelegate:", 0);
        objc_release(v14);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
        -[DLWChainSocket removeSocket:](v15, "removeSocket:", v5);
        objc_release(v15);
        -[DLWXHTTP1Socket setDownload:](self, "setDownload:", 0);
      }
      goto LABEL_8;
    }
    v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    objc_release(v19);
    if ( v19 )
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
      -[DLWChainSocket setDelegate:](v20, "setDelegate:", 0);
      objc_release(v20);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
      -[DLWChainSocket removeSocket:](v21, "removeSocket:", v5);
      objc_release(v21);
      -[DLWXHTTP1Socket setUpload:](self, "setUpload:", 0);
    }
  }
LABEL_9:
  objc_release(v5);
}
