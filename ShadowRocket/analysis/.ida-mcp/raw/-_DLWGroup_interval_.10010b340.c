// -[DLWGroup interval] @ 0x10010b340
int __cdecl -[DLWGroup interval](DLWGroup *self, SEL a2)
{
  DLWGroupManager *v2; // x19
  int v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
  v3 = -[DLWGroupManager interval](v2, "interval");
  objc_release(v2);
  if ( v3 )
    return v3;
  else
    return 600;
}
