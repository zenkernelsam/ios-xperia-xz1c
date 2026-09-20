// -[DLWHTTP2H1Simulator sendDataFrame:] @ 0x1000ef80c
void __cdecl -[DLWHTTP2H1Simulator sendDataFrame:](DLWHTTP2H1Simulator *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  NSNumber *v6; // x22
  void *v7; // x20
  void *v8; // x21
  void *v9; // x22
  void *v10; // x23
  void *v11; // x22
  int v12; // w23
  void *v13; // x22
  void *v14; // x21
  void *v15; // x22
  void *v16; // x21
  char __str[32]; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "streamId")));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  objc_release(v5);
  if ( v7 && (unsigned int)objc_msgSend(v7, "isConnected") )
  {
    if ( (unsigned int)objc_msgSend(v7, "isChunked") )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
      v10 = objc_msgSend(v9, "length");
      objc_release(v9);
      if ( v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
        v12 = snprintf(__str, 0x20u, "%lx\r\n", objc_msgSend(v11, "length"));
        objc_release(v11);
        objc_msgSend(v8, "appendBytes:length:", __str, v12);
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
        objc_msgSend(v8, "appendData:", v13);
        objc_release(v13);
        objc_msgSend(v8, "appendBytes:length:", "\r\n", 2);
      }
      if ( (unsigned int)objc_msgSend(v4, "hasFlag:", 1) )
      {
        objc_msgSend(v8, "appendBytes:length:", "0\r\n\r\n", 5);
        objc_msgSend(v7, "setIsRequestComplete:", 1);
      }
      if ( objc_msgSend(v8, "length") )
        objc_msgSend(v7, "writeData:", v8);
      objc_release(v8);
    }
    else
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
      v15 = objc_msgSend(v14, "length");
      objc_release(v14);
      if ( v15 )
      {
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
        objc_msgSend(v7, "writeData:", v16);
        objc_release(v16);
      }
      if ( (unsigned int)objc_msgSend(v4, "hasFlag:", 1) )
        objc_msgSend(v7, "setIsRequestComplete:", 1);
    }
  }
  objc_release(v7);
  objc_release(v4);
}
