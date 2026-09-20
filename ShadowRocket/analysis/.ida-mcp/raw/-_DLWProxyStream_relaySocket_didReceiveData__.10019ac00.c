// -[DLWProxyStream relaySocket:didReceiveData:] @ 0x10019ac00
void __cdecl -[DLWProxyStream relaySocket:didReceiveData:](DLWProxyStream *self, SEL a2, id a3, id a4)
{
  id v6; // x23
  void *v7; // x19
  void *v8; // x21
  char *v9; // x22
  void *v10; // x24
  void *v11; // x21
  void *v12; // x24
  void *v13; // x22
  void *v14; // x24
  unsigned int v15; // w23
  char *v16; // x23
  char *v17; // x23
  char *v18; // x23
  void *v19; // x24
  GCDAsyncUdpSocket *v20; // x23
  NSData *v21; // x20

  v6 = objc_retain(a3);
  v7 = objc_msgSend(a4, "mutableCopy");
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketId"));
  v9 = (char *)objc_msgSend(v8, "rangeOfString:options:", CFSTR(":"), 4);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketId"));
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "substringToIndex:", v9));
  objc_release(v10);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketId"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "substringFromIndex:", v9 + 1));
  objc_release(v12);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketData"));
  objc_release(v6);
  v15 = (unsigned int)objc_msgSend(v14, "intValue");
  objc_release(v14);
  if ( v15 == 4 )
  {
    objc_msgSend(v7, "replaceBytesInRange:withBytes:length:", 0, 0, 0, 22);
    v17 = (char *)objc_msgSend(objc_retainAutorelease(v7), "mutableBytes");
    v17[3] = 4;
    inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v11), "UTF8String"), v17 + 4);
    *((_WORD *)v17 + 10) = bswap32((unsigned int)objc_msgSend(v13, "intValue")) >> 16;
  }
  else if ( v15 == 1 )
  {
    objc_msgSend(v7, "replaceBytesInRange:withBytes:length:", 0, 0, 0, 10);
    v16 = (char *)objc_msgSend(objc_retainAutorelease(v7), "mutableBytes");
    v16[3] = 1;
    inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v11), "UTF8String"), v16 + 4);
    *((_WORD *)v16 + 4) = bswap32((unsigned int)objc_msgSend(v13, "intValue")) >> 16;
  }
  else
  {
    v18 = (char *)objc_msgSend(v11, "length");
    objc_msgSend(v7, "replaceBytesInRange:withBytes:length:", 0, 0, 0, v18 + 7);
    v19 = objc_msgSend(objc_retainAutorelease(v7), "mutableBytes");
    *((_BYTE *)v19 + 3) = 3;
    *((_BYTE *)v19 + 4) = (unsigned __int8)objc_msgSend(v11, "length");
    memcpy(
      (char *)v19 + 5,
      objc_msgSend(objc_retainAutorelease(v11), "UTF8String"),
      (size_t)objc_msgSend(v11, "length"));
    *(_WORD *)&v18[(_QWORD)v19 + 5] = bswap32((unsigned int)objc_msgSend(v13, "intValue")) >> 16;
  }
  v20 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream udpSocket](self, "udpSocket"));
  v21 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5Address](self, "socks5Address"));
  -[GCDAsyncUdpSocket sendData:toAddress:withTimeout:tag:](v20, "sendData:toAddress:withTimeout:tag:", v7, v21, 1, -1.0);
  objc_release(v21);
  objc_release(v20);
  objc_release(v13);
  objc_release(v11);
  objc_release(v7);
}
