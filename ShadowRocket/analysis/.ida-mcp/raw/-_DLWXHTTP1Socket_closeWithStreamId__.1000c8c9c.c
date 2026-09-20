// -[DLWXHTTP1Socket closeWithStreamId:] @ 0x1000c8c9c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP1Socket closeWithStreamId:](DLWXHTTP1Socket *self, SEL a2, unsigned int a3)
{
  DLWChainSocket *v4; // x20
  DLWChainSocket *v5; // x20
  DLWChainSocket *v6; // x20
  DLWChainSocket *v7; // x20
  DLWDispatchTimer *v8; // x20
  DLWDispatchTimer *v9; // x20

  -[DLWXHTTPSocket cleanup](self, "cleanup", *(_QWORD *)&a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    -[DLWXHTTP1Socket setUpload:](self, "setUpload:", 0);
    -[DLWChainSocket setDelegate:](v5, "setDelegate:", 0);
    -[DLWChainSocket teardown](v5, "teardown");
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
    -[DLWXHTTP1Socket setDownload:](self, "setDownload:", 0);
    -[DLWChainSocket setDelegate:](v7, "setDelegate:", 0);
    -[DLWChainSocket teardown](v7, "teardown");
    objc_release(v7);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket timer](self, "timer"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket timer](self, "timer"));
    -[DLWDispatchTimer stop](v9, "stop");
    objc_release(v9);
    -[DLWXHTTP1Socket setTimer:](self, "setTimer:", 0);
  }
}
