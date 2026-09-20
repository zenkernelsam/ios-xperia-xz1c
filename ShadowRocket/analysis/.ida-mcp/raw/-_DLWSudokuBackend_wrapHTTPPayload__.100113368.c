// -[DLWSudokuBackend wrapHTTPPayload:] @ 0x100113368 size=0x150
id __cdecl -[DLWSudokuBackend wrapHTTPPayload:](DLWSudokuBackend *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSudokuConfig *v5; // x21
  DLWSudokuConfig *v6; // x22
  unsigned int v7; // w23
  DLWSudokuConfig *v8; // x21
  unsigned int v9; // w22
  id v10; // x0
  void *v11; // x20
  _OWORD v13[2]; // [xsp+0h] [xbp-50h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  if ( !-[DLWSudokuConfig httpMaskEnabled](v5, "httpMaskEnabled") )
  {
    objc_release(v5);
    goto LABEL_9;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  v7 = -[DLWSudokuConfig httpMaskMode](v6, "httpMaskMode");
  objc_release(v6);
  objc_release(v5);
  if ( !v7 )
  {
LABEL_9:
    v10 = objc_retain(v4);
    goto LABEL_10;
  }
  if ( !objc_msgSend(v4, "length") )
    goto LABEL_12;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config", 0, 0, 0, 0));
  v9 = -[DLWSudokuConfig httpMaskMode](v8, "httpMaskMode");
  objc_release(v8);
  if ( v9 != 1 )
  {
LABEL_11:
    sudoku_buf_free(v13);
    goto LABEL_12;
  }
  if ( !-[DLWSudokuBackend httpTransportReady](self, "httpTransportReady") )
  {
LABEL_12:
    v11 = 0;
    goto LABEL_13;
  }
  if ( !(unsigned int)wa_sudoku_httpmask_websocket_write_frame(
                        v13,
                        2,
                        1,
                        objc_msgSend(objc_retainAutorelease(v4), "bytes"),
                        objc_msgSend(v4, "length")) )
    goto LABEL_11;
  v10 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v13));
LABEL_10:
  v11 = v10;
LABEL_13:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v11);
}