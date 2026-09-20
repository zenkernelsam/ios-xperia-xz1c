// -[DLWSudokuBackend sendClientHello] @ 0x100112248 size=0x314
bool __cdecl -[DLWSudokuBackend sendClientHello](DLWSudokuBackend *self, SEL a2)
{
  NSMutableData *v3; // x20
  DLWSudokuConfig *v4; // x21
  DLWSudokuConfig *v5; // x22
  unsigned int v6; // w23
  id v7; // x21
  NSMutableData *v8; // x22
  bool v9; // w19
  DLWSudokuConfig *v10; // x21
  DLWSudokuConfig *v11; // x22
  unsigned int v12; // w23
  NSMutableData *v13; // x21
  DLWSudokuConfig *v14; // x21
  unsigned int v15; // w22
  DLWLogger *v16; // x21
  DLWServer *v17; // x22
  NSString *v18; // x23
  DLWSudokuConfig *v19; // x24
  DLWBackendDelegate *v20; // x19
  _OWORD v22[2]; // [xsp+10h] [xbp-50h] BYREF

  memset(v22, 0, sizeof(v22));
  if ( (unsigned int)wa_sudoku_client_start(self->_client, v22) )
  {
    v3 = (NSMutableData *)objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v22));
    if ( -[NSMutableData length](v3, "length") )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
      if ( -[DLWSudokuConfig httpMaskEnabled](v4, "httpMaskEnabled") )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
        v6 = -[DLWSudokuConfig httpMaskMode](v5, "httpMaskMode");
        objc_release(v5);
        objc_release(v4);
        if ( !v6 )
        {
          v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend legacyHTTPMaskHeader](self, "legacyHTTPMaskHeader"));
          v8 = objc_retainAutoreleasedReturnValue(
                 +[NSMutableData dataWithCapacity:](
                   &OBJC_CLASS___NSMutableData,
                   "dataWithCapacity:",
                   (char *)objc_msgSend(v7, "length") + -[NSMutableData length](v3, "length")));
          -[NSMutableData appendData:](v8, "appendData:", v7);
          -[NSMutableData appendData:](v8, "appendData:", v3);
          objc_release(v3);
          objc_release(v7);
          v3 = v8;
          goto LABEL_17;
        }
      }
      else
      {
        objc_release(v4);
      }
      v10 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
      if ( -[DLWSudokuConfig httpMaskEnabled](v10, "httpMaskEnabled") )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
        v12 = -[DLWSudokuConfig httpMaskMode](v11, "httpMaskMode");
        objc_release(v11);
        objc_release(v10);
        if ( v12 == 1 )
        {
          v13 = (NSMutableData *)objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend wrapHTTPPayload:](self, "wrapHTTPPayload:", v3));
          objc_release(v3);
          if ( !-[NSMutableData length](v13, "length") )
          {
            v9 = -[DLWSudokuBackend markFailed](self, "markFailed");
            v3 = v13;
            goto LABEL_18;
          }
          v3 = v13;
          goto LABEL_17;
        }
      }
      else
      {
        objc_release(v10);
      }
      v14 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
      v15 = -[DLWSudokuConfig httpMaskEnabled](v14, "httpMaskEnabled");
      objc_release(v14);
      if ( !v15 )
      {
LABEL_17:
        -[DLWSudokuBackend setSudokuState:](
          self,
          "setSudokuState:",
          -[DLWSudokuBackend sudokuState](self, "sudokuState") | 2);
        v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
        -[DLWBackendDelegate writeProxyWithData:startWriting:](v20, "writeProxyWithData:startWriting:", v3, 0);
        objc_release(v20);
        v9 = 1;
        goto LABEL_18;
      }
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
        -[DLWLogger log:format:](
          v16,
          "log:format:",
          0,
          CFSTR("backend sudoku <%@> unsupported HTTP mask mode %s"),
          v18,
          wa_sudoku_httpmask_mode_name(-[DLWSudokuConfig httpMaskMode](v19, "httpMaskMode")));
        objc_release(v19);
        objc_release(v18);
        objc_release(v17);
        objc_release(v16);
      }
    }
    v9 = -[DLWSudokuBackend markFailed](self, "markFailed");
LABEL_18:
    objc_release(v3);
    return v9;
  }
  sudoku_buf_free(v22);
  return -[DLWSudokuBackend markFailed](self, "markFailed");
}