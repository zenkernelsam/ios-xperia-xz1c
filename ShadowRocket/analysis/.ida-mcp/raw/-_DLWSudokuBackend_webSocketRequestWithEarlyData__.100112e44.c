// -[DLWSudokuBackend webSocketRequestWithEarlyData:] @ 0x100112e44 size=0x2ec
id __cdecl -[DLWSudokuBackend webSocketRequestWithEarlyData:](DLWSudokuBackend *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  id v6; // x20
  DLWSudokuConfig *v7; // x23
  DLWServer *v8; // x24
  void *v9; // x22
  DLWServer *v10; // x25
  id v11; // x26
  id v12; // x22
  id v13; // x21
  DLWServer *v14; // x27
  NSString *v15; // x28
  NSString *v16; // x23
  DLWSudokuConfig *v17; // x24
  NSString *v18; // x25
  void *v19; // x28
  NSString *v20; // x21
  int v21; // w26
  const char *v23; // [xsp+0h] [xbp-A0h]
  void *v24; // [xsp+8h] [xbp-98h]
  _OWORD v25[2]; // [xsp+10h] [xbp-90h] BYREF
  _OWORD v26[2]; // [xsp+30h] [xbp-70h] BYREF

  v4 = objc_retain(a3);
  memset(v26, 0, sizeof(v26));
  if ( (unsigned int)wa_sudoku_httpmask_websocket_key(v26) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend stringFromSudokuBuffer:](self, "stringFromSudokuBuffer:", v26));
    -[DLWSudokuBackend setWebSocketKey:](self, "setWebSocketKey:", v5);
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(
           -[DLWSudokuBackend httpMaskAuthTokenForMode:method:path:](
             self,
             "httpMaskAuthTokenForMode:method:path:",
             1,
             CFSTR("GET"),
             CFSTR("/ws")));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v9 = (void *)-[DLWServer finalPort](v8, "finalPort");
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v10, "finalHost"));
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(
              -[DLWSudokuConfig httpMaskHostHeaderWithPort:fallbackHost:](
                v7,
                "httpMaskHostHeaderWithPort:fallbackHost:",
                v9,
                v11));
    }
    else
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v14, "host"));
      v12 = objc_retainAutoreleasedReturnValue(
              -[DLWSudokuConfig httpMaskHostHeaderWithPort:fallbackHost:](
                v7,
                "httpMaskHostHeaderWithPort:fallbackHost:",
                v9,
                v15));
      objc_release(v15);
      objc_release(v14);
    }
    objc_release(v11);
    objc_release(v10);
    objc_release(v8);
    objc_release(v7);
    memset(v25, 0, sizeof(v25));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend webSocketKey](self, "webSocketKey"));
    if ( -[NSString length](v16, "length") && objc_msgSend(v6, "length") )
    {
      v24 = objc_msgSend(objc_retainAutorelease(v12), "UTF8String");
      v17 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskPathRoot](v17, "httpMaskPathRoot"));
      v23 = -[NSString UTF8String](objc_retainAutorelease(v18), "UTF8String");
      v19 = objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
      v20 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend webSocketKey](self, "webSocketKey"));
      v21 = wa_sudoku_httpmask_websocket_request(
              v24,
              v23,
              v19,
              -[NSString UTF8String](objc_retainAutorelease(v20), "UTF8String"),
              objc_msgSend(objc_retainAutorelease(v4), "bytes"),
              objc_msgSend(v4, "length"),
              v25);
      objc_release(v20);
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
      if ( v21 )
      {
        v13 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v25));
LABEL_12:
        objc_release(v12);
        objc_release(v6);
        goto LABEL_13;
      }
    }
    else
    {
      objc_release(v16);
    }
    sudoku_buf_free(v25);
    v13 = 0;
    goto LABEL_12;
  }
  v13 = 0;
LABEL_13:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v13);
}