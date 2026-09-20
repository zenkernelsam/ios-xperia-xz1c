// -[DLWSudokuConfig initWithServer:] @ 0x1001145ac
DLWSudokuConfig *__cdecl -[DLWSudokuConfig initWithServer:](DLWSudokuConfig *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSudokuConfig *v5; // x20
  void *v6; // x21
  NSString *v7; // x0
  NSString *method; // x8
  NSString *v9; // x0
  NSString *obfs; // x8
  void *v11; // x21
  void *v12; // x0
  void *v13; // x22
  void *v14; // x1
  objc_super v16; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWSudokuConfig;
  v5 = -[DLWSudokuConfig init](&v16, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "method"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "lowercaseString"));
    method = v5->_method;
    v5->_method = v7;
    objc_release(method);
    objc_release(v6);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfs"));
    obfs = v5->_obfs;
    v5->_obfs = v9;
    objc_release(obfs);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfsParams"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "options"));
    v13 = v12;
    if ( v12 )
      v14 = v12;
    else
      v14 = (void *)__NSDictionary0__;
    objc_storeStrong((id *)&v5->_options, v14);
    objc_release(v13);
    objc_release(v11);
    -[DLWSudokuConfig parseMethodAndRecordOptions](v5, "parseMethodAndRecordOptions");
    -[DLWSudokuConfig parseHTTPMask](v5, "parseHTTPMask");
  }
  objc_release(v4);
  return v5;
}
