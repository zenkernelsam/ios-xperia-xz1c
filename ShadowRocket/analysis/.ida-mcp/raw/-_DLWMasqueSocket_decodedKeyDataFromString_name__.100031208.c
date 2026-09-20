// -[DLWMasqueSocket decodedKeyDataFromString:name:] @ 0x100031208
id __cdecl -[DLWMasqueSocket decodedKeyDataFromString:name:](DLWMasqueSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void *v7; // x20
  DLWLogger *v8; // x21
  NSData *v9; // x23
  DLWLogger *v10; // x22
  NSString *v11; // x22
  DLWLogger *v12; // x0
  DLWLogger *v13; // x23
  NSString *v14; // x22

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "dlw_trim"));
  if ( !objc_msgSend(v7, "length") )
  {
    if ( byte_100804E10 != 1 )
    {
      v10 = 0;
      goto LABEL_13;
    }
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v8, "log:format:", 1, CFSTR("masque <%@> missing %@"), v11, v6);
    v12 = (DLWLogger *)v11;
    goto LABEL_10;
  }
  v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v7));
  if ( !-[DLWLogger length](v8, "length") )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64UrlEncodedString:](&OBJC_CLASS___NSData, "dataWithBase64UrlEncodedString:", v7));
    objc_release(v8);
    v8 = (DLWLogger *)v9;
  }
  if ( !-[DLWLogger length](v8, "length") )
  {
    if ( byte_100804E10 != 1 )
    {
LABEL_11:
      v10 = 0;
      goto LABEL_12;
    }
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v13, "log:format:", 1, CFSTR("masque <%@> invalid base64 %@"), v14, v6);
    objc_release(v14);
    v12 = v13;
LABEL_10:
    objc_release(v12);
    goto LABEL_11;
  }
  v8 = objc_retain(v8);
  v10 = v8;
LABEL_12:
  objc_release(v8);
LABEL_13:
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
