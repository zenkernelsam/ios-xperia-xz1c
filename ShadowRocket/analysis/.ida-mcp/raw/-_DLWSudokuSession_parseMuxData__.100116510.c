// -[DLWSudokuSession parseMuxData:] @ 0x100116510 size=0x238
void __cdecl -[DLWSudokuSession parseMuxData:](DLWSudokuSession *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSUInteger v6; // x22
  NSMutableData *v7; // x21
  NSMutableData *v8; // x22
  NSUInteger v9; // x21
  NSMutableData *v10; // x22
  void *v11; // x23
  NSMutableData *v12; // x24
  NSMutableData *v13; // x22
  NSMutableData *v14; // x22
  NSUInteger v15; // x23
  NSMutableData *v16; // x21
  unsigned __int64 v17; // x21
  char *v18; // x20
  unsigned __int64 v19; // x22
  char *v20; // x0
  unsigned __int64 v21; // [xsp+8h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v21 = 0;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
    v6 = -[NSMutableData length](v5, "length");
    objc_release(v5);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
      -[NSMutableData appendData:](v7, "appendData:", v4);
      objc_release(v7);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
      v9 = -[NSMutableData length](v8, "length");
      objc_release(v8);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
      v11 = -[NSMutableData bytes](objc_retainAutorelease(v10), "bytes");
      v12 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
      LODWORD(v11) = -[DLWSudokuSession parseMuxBytes:length:consumed:](
                       self,
                       "parseMuxBytes:length:consumed:",
                       v11,
                       -[NSMutableData length](v12, "length"),
                       &v21);
      objc_release(v12);
      objc_release(v10);
      if ( (_DWORD)v11 )
      {
        v13 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
        -[NSMutableData dlw_consumePrefixLength:](v13, "dlw_consumePrefixLength:", v21);
        objc_release(v13);
        v14 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
        v15 = -[NSMutableData length](v14, "length");
        objc_release(v14);
        if ( !v15 && v9 > 0x40000 )
        {
          v16 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
          -[DLWSudokuSession setMuxIncoming:](self, "setMuxIncoming:", v16);
LABEL_10:
          objc_release(v16);
        }
      }
    }
    else if ( -[DLWSudokuSession parseMuxBytes:length:consumed:](
                self,
                "parseMuxBytes:length:consumed:",
                objc_msgSend(objc_retainAutorelease(v4), "bytes"),
                objc_msgSend(v4, "length"),
                &v21) )
    {
      v17 = v21;
      if ( v17 < (unsigned __int64)objc_msgSend(v4, "length") )
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession muxIncoming](self, "muxIncoming"));
        v18 = (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
        v19 = v21;
        v20 = (char *)objc_msgSend(v4, "length");
        -[NSMutableData appendBytes:length:](v16, "appendBytes:length:", &v18[v19], &v20[-v21]);
        goto LABEL_10;
      }
    }
  }
  objc_release(v4);
}