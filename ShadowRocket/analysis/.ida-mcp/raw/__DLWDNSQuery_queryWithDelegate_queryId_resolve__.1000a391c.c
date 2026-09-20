// +[DLWDNSQuery queryWithDelegate:queryId:resolve:] @ 0x1000a391c
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWDNSQuery queryWithDelegate:queryId:resolve:](id a1, SEL a2, id a3, unsigned __int16 a4, bool a5)
{
  _BOOL8 v5; // x19
  __int16 v6; // w8
  unsigned __int16 v7; // w22
  id v8; // x21
  NSString *v9; // x19
  void *v10; // x20

  v5 = a5;
  v6 = (a4 & 1) == 0 && a5;
  v7 = a4 - v6;
  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d:%hu"), v5, v7));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "DNSQueryForQueryKey:", v9));
  objc_release(v8);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v10);
}
