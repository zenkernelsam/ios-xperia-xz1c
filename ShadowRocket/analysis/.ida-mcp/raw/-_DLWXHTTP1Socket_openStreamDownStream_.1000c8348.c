// -[DLWXHTTP1Socket openStreamDownStream] @ 0x1000c8348
void __cdecl -[DLWXHTTP1Socket openStreamDownStream](DLWXHTTP1Socket *self, SEL a2)
{
  DLWXHTTPConfig *v3; // x19
  unsigned int v4; // w21
  id v5; // x19
  DLWChainSocket *v6; // x21
  DLWChainSocket *v7; // x0
  DLWChainSocket *v8; // x21
  DLWChainSocket *v9; // x20
  DLWNetworkUsage *v10; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v4 = -[DLWXHTTPConfig isStreamOne](v3, "isStreamOne");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket generateChunkHeaderData](self, "generateChunkHeaderData"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    -[DLWChainSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v5, 0, -1.0);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket generateHeaderData](self, "generateHeaderData"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
    -[DLWChainSocket writeData:withTimeout:tag:](v8, "writeData:withTimeout:tag:", v5, 0, -1.0);
    objc_release(v8);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
  }
  v9 = v7;
  -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
    v7,
    "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
    0,
    0,
    4096,
    1,
    -1.0);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v10, "proxyOutBytes:", objc_msgSend(v5, "length"));
  objc_release(v10);
  objc_release(v5);
}
