// +[DLWCert fromString:] @ 0x10018f010
id __cdecl +[DLWCert fromString:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  DLWCert *v5; // x0
  DLWCert *v6; // x0
  DLWCert *v7; // x20

  v3 = objc_retain(a3);
  v4 = objc_msgSend(v3, "length");
  v5 = objc_alloc(&OBJC_CLASS___DLWCert);
  if ( (unsigned __int64)v4 > 0xFE )
    v6 = -[DLWCert initWithContent:](v5, "initWithContent:", v3);
  else
    v6 = -[DLWCert initWithName:](v5, "initWithName:", v3);
  v7 = v6;
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
