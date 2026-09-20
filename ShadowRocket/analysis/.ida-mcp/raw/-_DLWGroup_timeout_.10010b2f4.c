// -[DLWGroup timeout] @ 0x10010b2f4
int __cdecl -[DLWGroup timeout](DLWGroup *self, SEL a2)
{
  DLWGroupManager *v2; // x19
  int v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
  v3 = -[DLWGroupManager timeout](v2, "timeout");
  objc_release(v2);
  if ( v3 )
    return v3;
  else
    return 5;
}
