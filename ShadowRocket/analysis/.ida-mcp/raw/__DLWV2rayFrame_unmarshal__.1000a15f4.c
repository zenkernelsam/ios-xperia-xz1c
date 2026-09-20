// +[DLWV2rayFrame unmarshal:] @ 0x1000a15f4
id __cdecl +[DLWV2rayFrame unmarshal:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x1
  __int64 v5; // x20
  DLWLogger *v6; // x21
  char *v7; // x20
  unsigned __int16 v9; // [xsp+Eh] [xbp-22h] BYREF

  v3 = objc_retain(a3);
  v9 = 0;
  objc_msgSend(v3, "getBytes:range:", &v9, 0, 2);
  v5 = bswap32(v9) >> 16;
  if ( (unsigned int)v5 >= 0x201 )
  {
    if ( byte_100804E10 != 1 )
    {
      v7 = 0;
      goto LABEL_8;
    }
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v6, "log:format:", 0, CFSTR("unmarshal error => %hu"), v5);
    v7 = 0;
    goto LABEL_6;
  }
  v7 = (char *)objc_opt_new(&OBJC_CLASS___DLWV2rayFrame, v4);
  objc_msgSend(v3, "getBytes:range:", &v9, 2, 2);
  objc_msgSend(v7, "setSessionId:", bswap32(v9) >> 16);
  objc_msgSend(v3, "getBytes:range:", v7 + 8, 4, 1);
  objc_msgSend(v3, "getBytes:range:", v7 + 9, 5, 1);
  if ( (unsigned __int64)objc_msgSend(v3, "length") >= 7 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "subdataWithRange:", 6, (char *)objc_msgSend(v3, "length") - 6));
    objc_msgSend(v7, "setPayload:", v6);
LABEL_6:
    objc_release(v6);
  }
LABEL_8:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
