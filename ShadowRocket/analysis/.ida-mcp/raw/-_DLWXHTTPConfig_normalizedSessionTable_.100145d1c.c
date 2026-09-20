// -[DLWXHTTPConfig normalizedSessionTable] @ 0x100145d1c size=0x174
id __cdecl -[DLWXHTTPConfig normalizedSessionTable](DLWXHTTPConfig *self, SEL a2)
{
  NSString *v3; // x20
  NSString *v4; // x21
  unsigned int v5; // w22
  NSString *v6; // x21
  id v7; // x0
  void *v8; // x22
  NSString *v9; // x0
  __CFString *v10; // x0
  __CFString *v11; // x20
  __CFString *v12; // x0
  __CFString *v13; // x19
  DLWXHTTPRangeConfig *v14; // x21
  unsigned int v15; // w19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionTable](self, "sessionTable"));
  if ( !-[NSString length](v3, "length") )
  {
    objc_release(v3);
    goto LABEL_6;
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionTable](self, "sessionTable"));
  v5 = -[NSString isEqualToString:](v4, "isEqualToString:", CFSTR("uuid"));
  objc_release(v4);
  objc_release(v3);
  if ( v5 )
  {
LABEL_6:
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionTable](self, "sessionTable"));
    v11 = v10;
    if ( !v10 )
      v10 = &stru_100735290;
    v12 = objc_retain(v10);
    goto LABEL_9;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionTable](self, "sessionTable"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig predefinedSessionTableForName:](self, "predefinedSessionTableForName:", v6));
  v8 = v7;
  if ( v7 )
    v9 = (NSString *)objc_retain(v7);
  else
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionTable](self, "sessionTable"));
  v11 = (__CFString *)v9;
  objc_release(v8);
  objc_release(v6);
  if ( !-[DLWXHTTPConfig isSafeSessionTable:](self, "isSafeSessionTable:", v11)
    || (v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionLength](self, "sessionLength")),
        v15 = -[DLWXHTTPConfig sessionTable:hasEnoughRoomForLength:](
                self,
                "sessionTable:hasEnoughRoomForLength:",
                v11,
                v14),
        objc_release(v14),
        !v15) )
  {
    v13 = &stru_100735290;
    goto LABEL_15;
  }
  v12 = objc_retain(v11);
  v11 = v12;
LABEL_9:
  v13 = v12;
LABEL_15:
  objc_release(v11);
  return objc_autoreleaseReturnValue(v13);
}