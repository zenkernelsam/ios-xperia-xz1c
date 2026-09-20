// -[DLWSudokuConfig httpMaskHostHeaderWithPort:fallbackHost:] @ 0x100115168
id __cdecl -[DLWSudokuConfig httpMaskHostHeaderWithPort:fallbackHost:](
        DLWSudokuConfig *self,
        SEL a2,
        unsigned __int16 a3,
        id a4)
{
  id v5; // x19
  NSString *v6; // x23
  NSString *v7; // x0
  NSString *v8; // x20
  char *v9; // x23
  __CFString *v10; // x21
  __CFString *v11; // x22
  __CFString *v12; // x0
  __int128 v14; // [xsp+0h] [xbp-50h] BYREF
  __int128 v15; // [xsp+10h] [xbp-40h]

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskHost](self, "httpMaskHost"));
  if ( -[NSString length](v6, "length") )
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskHost](self, "httpMaskHost"));
  else
    v7 = (NSString *)objc_retain(v5);
  v8 = v7;
  objc_release(v6);
  if ( -[DLWSudokuConfig httpMaskHasExplicitPort](self, "httpMaskHasExplicitPort") )
    -[DLWSudokuConfig httpMaskPort](self, "httpMaskPort");
  v14 = 0u;
  v15 = 0u;
  v9 = -[NSString UTF8String](objc_retainAutorelease(v8), "UTF8String");
  -[DLWSudokuConfig httpMaskTLSEnabled](self, "httpMaskTLSEnabled");
  v10 = &stru_100735290;
  if ( (unsigned int)wa_sudoku_httpmask_host_header(v9) )
  {
    v11 = (__CFString *)objc_msgSend(
                          objc_alloc((Class)&OBJC_CLASS___NSString),
                          "initWithBytes:length:encoding:",
                          (_QWORD)v15,
                          (_QWORD)v14,
                          4);
    sudoku_buf_free(&v14);
    if ( v11 )
      v12 = v11;
    else
      v12 = &stru_100735290;
    v10 = objc_retain(v12);
    objc_release(v11);
  }
  objc_release(v8);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v10);
}
