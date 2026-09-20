// -[DLWServer preparedECHConfigForPeer:] @ 0x1000aded8
id __cdecl -[DLWServer preparedECHConfigForPeer:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSContext *v5; // x21
  id v6; // x20
  id v7; // x22
  void *v8; // x23
  void *v9; // x22
  id v10; // x21

  v4 = objc_retain(a3);
  if ( -[DLWServer supportsECH](self, "supportsECH") )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:](v5, "resultForDomain:", v4));
  }
  else
  {
    if ( !-[DLWServer supportsRemoteECH](self, "supportsRemoteECH") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer rawECH](self, "rawECH"));
      goto LABEL_11;
    }
    v5 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](self, "serverECH"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "cacheKey"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:](v5, "resultForDomain:", v8));
    objc_release(v8);
    objc_release(v7);
  }
  objc_release(v5);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ech"));
  if ( objc_msgSend(v9, "length") && ((unsigned int)objc_msgSend(v6, "isExpired") & 1) == 0 )
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ech"));
  else
    v10 = 0;
  objc_release(v9);
  objc_release(v6);
LABEL_11:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}
