// -[DLWDohSocket submitRequest:] @ 0x1001a690c size=0x268
bool __cdecl -[DLWDohSocket submitRequest:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSServer *v5; // x21
  unsigned int v6; // w22
  unsigned __int8 v7; // w0
  void *v8; // x21
  DLWDNSServer *v9; // x23
  id v10; // x24
  DLWDNSServer *v11; // x25
  id v12; // x26
  NSString *v13; // x27
  bool v14; // w22
  NSMutableArray *v15; // x21
  NSMutableArray *v16; // x21
  void *v17; // x22
  NSMutableArray *v18; // x20

  v4 = objc_retain(a3);
  -[DLWDohSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( (self->flags & 1) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer path](v9, "path"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer peer](v11, "peer"));
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("POST %@ HTTP/1.1\r\nHost: %@\r\nContent-Type: application/dns-message\r\nAccept: application/dns-message\r\nContent-Length: %ld\r\n\r\n"),
              v10,
              v12,
              objc_msgSend(v4, "length")));
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
    objc_msgSend(
      v8,
      "appendBytes:length:",
      -[NSString UTF8String](objc_retainAutorelease(v13), "UTF8String"),
      -[NSString length](v13, "length"));
    objc_msgSend(v8, "appendData:", v4);
    v14 = 1;
    -[DLWDobSocket writeSocketData:tag:](self, "writeSocketData:tag:", v8, 1);
    objc_release(v13);
    objc_release(v8);
  }
  else if ( self->session )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v6 = -[DLWDNSServer isPOST](v5, "isPOST");
    objc_release(v5);
    if ( v6 )
      v7 = -[DLWDohSocket submitPostRequest:](self, "submitPostRequest:", v4);
    else
      v7 = -[DLWDohSocket submitGetRequest:](self, "submitGetRequest:", v4);
    v14 = v7;
  }
  else
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
    -[NSMutableArray addObject:](v15, "addObject:", v4);
    objc_release(v15);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
    v17 = -[NSMutableArray count](v16, "count");
    objc_release(v16);
    if ( (unsigned __int64)v17 >= 0xB )
    {
      -[DLWDNSBaseSocket setTxPackets:](
        self,
        "setTxPackets:",
        (char *)-[DLWDNSBaseSocket txPackets](self, "txPackets") - 1);
      v18 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
      -[NSMutableArray removeObjectAtIndex:](v18, "removeObjectAtIndex:", 0);
      objc_release(v18);
    }
    v14 = 0;
  }
  objc_release(v4);
  return v14;
}