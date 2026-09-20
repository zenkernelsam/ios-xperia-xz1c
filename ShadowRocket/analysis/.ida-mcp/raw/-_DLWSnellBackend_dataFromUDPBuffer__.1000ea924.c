// -[DLWSnellBackend dataFromUDPBuffer:] @ 0x1000ea924 size=0x94
id __cdecl -[DLWSnellBackend dataFromUDPBuffer:](DLWSnellBackend *self, SEL a2, wa_buf_s *a3)
{
  unsigned __int64 var2; // x8
  int v5; // w9
  unsigned __int64 v6; // x2
  NSData *v7; // x20

  var2 = a3->var2;
  if ( !var2 )
    goto LABEL_7;
  v5 = *(unsigned __int8 *)a3->var4;
  if ( v5 == 4 )
  {
    v6 = 7;
  }
  else
  {
    if ( v5 != 6 )
      goto LABEL_7;
    v6 = 19;
  }
  if ( v6 <= var2 )
  {
    sub_1000C189C(a3, 0);
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             a3->var4,
             a3->var2,
             1));
    sub_1000C1580(a3);
    return objc_autoreleaseReturnValue(v7);
  }
LABEL_7:
  v7 = 0;
  return objc_autoreleaseReturnValue(v7);
}