// +[DLWMkcpSegment segmentWithData:] @ 0x100450a84
id __cdecl +[DLWMkcpSegment segmentWithData:](id a1, SEL a2, id a3)
{
  id v3; // x20
  id *v4; // x8
  __objc2_class **v5; // x9
  void *v6; // x19
  unsigned int v7; // w21
  id v8; // x20
  char v10; // [xsp+Fh] [xbp-21h] BYREF

  v10 = 0;
  v3 = objc_retain(a3);
  objc_msgSend(v3, "getBytes:range:", &v10, 2, 1);
  v4 = (id *)&classRef_DLWMkcpDataSegment;
  v5 = &classRef_DLWMkcpAckSegment;
  if ( v10 )
    v5 = &classRef_DLWMkcpCmdOnlySegment;
  if ( v10 != 1 )
    v4 = (id *)v5;
  v6 = objc_msgSend(*v4, "new");
  v7 = (unsigned int)objc_msgSend(v6, "parse:", v3);
  objc_release(v3);
  if ( v7 )
    v8 = objc_retain(v6);
  else
    v8 = 0;
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}
