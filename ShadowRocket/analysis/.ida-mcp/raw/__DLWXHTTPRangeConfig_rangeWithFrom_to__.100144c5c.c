// +[DLWXHTTPRangeConfig rangeWithFrom:to:] @ 0x100144c5c
id __cdecl +[DLWXHTTPRangeConfig rangeWithFrom:to:](id a1, SEL a2, unsigned int a3, unsigned int a4)
{
  __int64 v4; // x19
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x2

  LODWORD(v4) = a4;
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWXHTTPRangeConfig, a2);
  v7 = v6;
  if ( a3 >= (unsigned int)v4 )
    v8 = (unsigned int)v4;
  else
    v8 = a3;
  if ( a3 <= (unsigned int)v4 )
    v4 = (unsigned int)v4;
  else
    v4 = a3;
  objc_msgSend(v6, "setFrom:", v8);
  objc_msgSend(v7, "setTo:", v4);
  return objc_autoreleaseReturnValue(v7);
}
