// -[DLWSudokuBackend consumeHTTPResponseHeaderAppendingTo:state:] @ 0x1001135dc size=0x29c
bool __cdecl -[DLWSudokuBackend consumeHTTPResponseHeaderAppendingTo:state:](
        DLWSudokuBackend *self,
        SEL a2,
        id *a3,
        signed __int64 *a4)
{
  bool v7; // w21
  NSMutableData *v8; // x23
  unsigned __int8 *v9; // x22
  NSMutableData *v10; // x24
  int v11; // w22
  DLWSudokuConfig *v12; // x22
  unsigned int v13; // w23
  NSMutableData *v14; // x23
  void *v15; // x22
  unsigned __int64 v16; // x24
  NSString *v17; // x25
  int v18; // w22
  NSMutableData *v19; // x20
  NSUInteger v20; // x21
  unsigned __int64 v21; // x22
  NSMutableData *v22; // x20
  NSMutableData *v23; // x21
  char *v24; // x22
  unsigned __int64 v25; // x24
  NSMutableData *v26; // x23
  char *v27; // x0
  __int128 v29; // [xsp+0h] [xbp-70h] BYREF
  __int128 v30; // [xsp+10h] [xbp-60h]
  unsigned __int64 v31; // [xsp+20h] [xbp-50h] BYREF
  int v32; // [xsp+2Ch] [xbp-44h] BYREF

  if ( -[DLWSudokuBackend httpTransportReady](self, "httpTransportReady") )
    return 1;
  v32 = 0;
  v31 = 0;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
  v9 = (unsigned __int8 *)-[NSMutableData bytes](objc_retainAutorelease(v8), "bytes");
  v10 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
  v11 = wa_sudoku_httpmask_response_header_read(v9, -[NSMutableData length](v10, "length"), &v32, &v31);
  objc_release(v10);
  objc_release(v8);
  if ( !v11 )
    return 0;
  if ( v11 < 0 || !v31 )
    goto LABEL_12;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  v13 = -[DLWSudokuConfig httpMaskMode](v12, "httpMaskMode");
  objc_release(v12);
  if ( v13 != 1 )
  {
    if ( v32 == 200 )
      goto LABEL_14;
LABEL_12:
    v7 = 0;
    *a4 = 18;
    return v7;
  }
  v29 = 0u;
  v30 = 0u;
  v14 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
  v15 = -[NSMutableData bytes](objc_retainAutorelease(v14), "bytes");
  v16 = v31;
  v17 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend webSocketKey](self, "webSocketKey"));
  v18 = wa_sudoku_httpmask_websocket_response_validate(
          v15,
          v16,
          -[NSString UTF8String](objc_retainAutorelease(v17), "UTF8String"),
          &v29);
  objc_release(v17);
  objc_release(v14);
  if ( !v18 || !(_QWORD)v29 )
  {
    sudoku_buf_free(&v29);
    if ( v18 )
      goto LABEL_14;
    goto LABEL_12;
  }
  *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", (_QWORD)v30)));
  sudoku_buf_free(&v29);
LABEL_14:
  v19 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
  v20 = -[NSMutableData length](v19, "length");
  v21 = v31;
  objc_release(v19);
  if ( v20 > v21 )
  {
    v22 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
    v24 = (char *)-[NSMutableData bytes](objc_retainAutorelease(v23), "bytes");
    v25 = v31;
    v26 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
    v27 = -[NSMutableData length](v26, "length");
    -[NSMutableData appendBytes:length:](v22, "appendBytes:length:", &v24[v25], &v27[-v31]);
    objc_release(v26);
    objc_release(v23);
    objc_release(v22);
  }
  -[DLWSudokuBackend setHttpResponseIncoming:](self, "setHttpResponseIncoming:", 0);
  v7 = 1;
  -[DLWSudokuBackend setHttpTransportReady:](self, "setHttpTransportReady:", 1);
  return v7;
}