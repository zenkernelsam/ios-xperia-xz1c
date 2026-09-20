// -[DLWXHTTP1Socket doWriteData:] @ 0x1000c87bc
void __cdecl -[DLWXHTTP1Socket doWriteData:](DLWXHTTP1Socket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWXHTTPConfig *v5; // x20
  unsigned int v6; // w22
  NSString *v7; // x20
  DLWChainSocket *v8; // x22
  NSData *v9; // x23
  DLWChainSocket *v10; // x22
  DLWChainSocket *v11; // x21
  id v12; // x22
  DLWNetworkUsage *v13; // x22
  void *v14; // x0
  void *v15; // x23
  NSData *v16; // x0
  DLWXHTTPConfig *v17; // x24
  NSString *v18; // x25
  NSNumber *v19; // x26
  id v20; // x23
  DLWChainSocket *v21; // x24
  DLWChainSocket *v22; // x21
  DLWNetworkUsage *v23; // x21

  v4 = objc_retain(a3);
  -[DLWXHTTPSocket setLastPostTime:](self, "setLastPostTime:", CFAbsoluteTimeGetCurrent());
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v6 = -[DLWXHTTPConfig isStreamOne](v5, "isStreamOne");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%llx\r\n"),
             objc_msgSend(v4, "length")));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v7, "dataUsingEncoding:", 4));
    -[DLWChainSocket writeData:withTimeout:tag:](v8, "writeData:withTimeout:tag:", v9, 4, -1.0);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    -[DLWChainSocket writeData:withTimeout:tag:](v10, "writeData:withTimeout:tag:", v4, 3, -1.0);
    objc_release(v10);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    v12 = objc_retainAutoreleasedReturnValue(+[GCDAsyncSocket CRLFData](&OBJC_CLASS___GCDAsyncSocket, "CRLFData"));
    -[DLWChainSocket writeData:withTimeout:tag:](v11, "writeData:withTimeout:tag:", v12, 5, -1.0);
    objc_release(v12);
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](
      v13,
      "proxyOutBytes:",
      (char *)objc_msgSend(v4, "length") + -[NSString length](v7, "length") + 2);
  }
  else
  {
    v7 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket generateSequenceRequestWithData:](self, "generateSequenceRequestWithData:", v4));
    v14 = objc_retainAutoreleasedReturnValue(-[NSString body](v7, "body"));
    v15 = v14;
    if ( v14 )
      v16 = objc_retain(v14);
    else
      v16 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    v13 = (DLWNetworkUsage *)v16;
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](v17, "uplinkHTTPMethod"));
    v19 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithUnsignedInteger:](
              &OBJC_CLASS___NSNumber,
              "numberWithUnsignedInteger:",
              -[DLWNetworkUsage length](v13, "length")));
    v20 = objc_retainAutoreleasedReturnValue(
            -[DLWXHTTPSocket http1HeaderDataForRequest:method:contentLength:chunked:connection:](
              self,
              "http1HeaderDataForRequest:method:contentLength:chunked:connection:",
              v7,
              v18,
              v19,
              0,
              0));
    objc_release(v19);
    objc_release(v18);
    objc_release(v17);
    v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    -[DLWChainSocket writeData:withTimeout:tag:](v21, "writeData:withTimeout:tag:", v20, 2, -1.0);
    objc_release(v21);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket upload](self, "upload"));
    -[DLWChainSocket writeData:withTimeout:tag:](v22, "writeData:withTimeout:tag:", v13, 3, -1.0);
    objc_release(v22);
    v23 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](
      v23,
      "proxyOutBytes:",
      (char *)objc_msgSend(v20, "length") + (_QWORD)-[DLWNetworkUsage length](v13, "length"));
    objc_release(v23);
    objc_release(v20);
  }
  objc_release(v13);
  objc_release(v7);
  objc_release(v4);
}
