// -[DLWCert parseOpenSSLData:password:] @ 0x10018f864
id __cdecl -[DLWCert parseOpenSSLData:password:](DLWCert *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  __int64 v8; // x0
  __int64 v9; // x22
  void *v10; // x23
  __int64 v11; // x0
  unsigned __int64 v12; // x23
  __int64 v13; // x25
  __int64 v14; // x24
  __int64 v15; // x0
  NSArray *v16; // x21
  int v18; // w0
  NSData *v19; // x22
  id v20; // x23
  NSString *v21; // x0
  NSString *subject; // x8
  int v23; // w21
  __int64 v24; // x24
  NSData *v25; // x25
  NSNumber *v26; // x24
  _QWORD v27[2]; // [xsp+0h] [xbp-80h] BYREF
  __int64 v28; // [xsp+10h] [xbp-70h] BYREF
  __int64 v29; // [xsp+18h] [xbp-68h] BYREF
  _QWORD v30[3]; // [xsp+20h] [xbp-60h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( v6 )
  {
    v28 = 0;
    v29 = 0;
    v8 = sub_1002EBC50();
    if ( v8 )
    {
      v9 = v8;
      if ( objc_msgSend(v7, "length") )
        v10 = objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
      else
        v10 = 0;
      v27[0] = objc_msgSend(objc_retainAutorelease(v6), "bytes");
      v27[1] = objc_msgSend(v6, "length");
      if ( (unsigned int)sub_1002E36D4(&v29, v9, v27, v10) )
      {
        v11 = sub_1002EBC68(v9);
        if ( v29 && (v12 = v11) != 0 )
        {
          v13 = v11 - 1;
          while ( 1 )
          {
            v14 = sub_1002EBD10(v9, v13);
            v15 = sub_1002FF964(v14, v29);
            if ( (_DWORD)v15 )
              break;
            sub_1002C902C(v15);
            if ( --v13 >= v12 )
              goto LABEL_12;
          }
          sub_1002EC0B8(v9, v13);
          sub_1002EBDD0(v9, sub_100191784, sub_10030A26C);
          if ( v14 )
          {
            v18 = sub_10030B160(v14, &v28);
            v19 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v28, v18));
            v20 = objc_retainAutoreleasedReturnValue(-[DLWCert getSubjectNameForCertificate:](self, "getSubjectNameForCertificate:", v14));
            v21 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWCert sanitizeFileNameString:](self, "sanitizeFileNameString:", v20));
            subject = self->_subject;
            self->_subject = v21;
            objc_release(subject);
            sub_10030A26C(v14);
            sub_1002DC00C(v28);
            v28 = 0;
            v23 = sub_1002EFAA0(v29, &v28);
            v24 = sub_1002CA430(v29);
            v25 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v28, v23));
            sub_1002CA1D0(v29);
            sub_1002DC00C(v28);
            v30[0] = v19;
            v30[1] = v25;
            v26 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v24));
            v30[2] = v26;
            v16 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v30, 3));
            objc_release(v26);
            objc_release(v20);
            objc_release(v19);
            objc_release(v25);
            goto LABEL_17;
          }
        }
        else
        {
LABEL_12:
          sub_1002EBDD0(v9, sub_100191784, sub_10030A26C);
        }
        if ( v29 )
          sub_1002CA1D0(v29);
      }
      else
      {
        sub_1002A65A8(v9);
      }
    }
  }
  v16 = (NSArray *)objc_retain(__NSArray0__);
LABEL_17:
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v16);
}
